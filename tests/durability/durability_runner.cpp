#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <cstdio>
#include <cstdlib>

#include <windows.h>

#include "file_mapper.hpp"
#include "file_backing_policy.hpp"

namespace {

static std::string utc_now_iso() {
    const auto t = std::time(nullptr);
    std::tm tm{};
    gmtime_s(&tm, &t);
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                  tm.tm_hour, tm.tm_min, tm.tm_sec);
    return buf;
}

static std::string run_id() { return utc_now_iso(); }

struct row final {
    std::string dur_id{};
    std::string phase{};
    std::string status{};
    std::string expected{};
    std::string actual{};
    std::string notes{};
};

static void write_cert_csv(const std::filesystem::path& out, const std::string& rid, const std::vector<row>& rows) {
    std::filesystem::create_directories(out.parent_path());
    std::ofstream f(out, std::ios::binary);
    f << "generated_utc,run_id,dur_id,phase,status,expected,actual,notes\n";
    const auto gen = utc_now_iso();
    for (const auto& r : rows) {
        f << gen << "," << rid << "," << r.dur_id << "," << r.phase << "," << r.status << ","
          << "\"" << r.expected << "\","
          << "\"" << r.actual << "\","
          << "\"";
        for (char c : r.notes) {
            if (c == '"') f << "\"\"";
            else if (c == '\n' || c == '\r') f << ' ';
            else f << c;
        }
        f << "\"\n";
    }
}

static void write_summary_csv(const std::filesystem::path& out, const std::string& rid, int total, int pass, int fail) {
    std::filesystem::create_directories(out.parent_path());
    std::ofstream f(out, std::ios::binary);
    f << "generated_utc,run_id,total,pass,fail,overall_status\n";
    const auto gen = utc_now_iso();
    f << gen << "," << rid << "," << total << "," << pass << "," << fail << "," << (fail == 0 ? "pass" : "fail") << "\n";
}

static std::vector<std::uint8_t> pattern_bytes() {
    // Fixed deterministic pattern. Sized small to keep test quick.
    std::vector<std::uint8_t> p(256);
    for (std::size_t i = 0; i < p.size(); ++i) p[i] = static_cast<std::uint8_t>((i * 131U + 17U) & 0xFFU);
    return p;
}

static std::string get_self_exe_path() {
    char buf[MAX_PATH]{};
    const auto n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    return std::string(buf, buf + n);
}

static std::string reopen_actual_from_exit_code(const int code) {
    if (code == 0) return "ok";
    // See child_reopen_verify() return codes.
    if (code == 2) return "setup_failure";
    if (code == 5) return "pattern_mismatch";
    if (code == 6) return "topology_missing";
    if (code == 7) return "unexpected_gen2_present";
    return "child_exit_" + std::to_string(code);
}

struct child_proc final {
    PROCESS_INFORMATION pi{};
};

static void touch_marker_file(const std::filesystem::path& markerPath) {
    std::filesystem::create_directories(markerPath.parent_path());
    std::ofstream f(markerPath, std::ios::binary);
    f << "1";
}

static bool wait_for_marker(const std::filesystem::path& markerPath, DWORD timeoutMs) {
    const DWORD start = GetTickCount();
    while (!std::filesystem::exists(markerPath)) {
        if (GetTickCount() - start > timeoutMs) return false;
        Sleep(20);
    }
    return true;
}

static ipc::physical_core::file_backing_policy make_policy(std::string& pathStorage, const std::filesystem::path& filePath, const bool createIfMissing, const bool requirePersistence) {
    ipc::physical_core::file_backing_policy policy{};
    policy.mode = ipc::physical_core::backing_mode::file_backed;
    pathStorage = filePath.string();
    policy.path = pathStorage.c_str();
    policy.create_if_missing = createIfMissing ? 1U : 0U;
    policy.require_persistence = requirePersistence ? 1U : 0U;
    return policy;
}

static child_proc spawn_child(const std::string& exe, const std::string& cmdline) {
    STARTUPINFOA si{};
    si.cb = sizeof(si);

    PROCESS_INFORMATION pi{};

    // CreateProcess needs mutable command line buffer.
    std::string cl = cmdline;
    if (!CreateProcessA(exe.c_str(), cl.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        child_proc cp{};
        cp.pi.hProcess = nullptr;
        cp.pi.hThread = nullptr;
        return cp;
    }
    child_proc cp{};
    cp.pi = pi;
    return cp;
}

static int wait_exit_code(HANDLE hProcess, DWORD timeoutMs) {
    if (hProcess == nullptr) return 255;
    const auto w = WaitForSingleObject(hProcess, timeoutMs);
    if (w != WAIT_OBJECT_0) return 255;
    DWORD code = 0;
    if (!GetExitCodeProcess(hProcess, &code)) return 255;
    return static_cast<int>(code);
}

static void terminate_child(child_proc& cp) {
    if (cp.pi.hProcess) {
        (void)TerminateProcess(cp.pi.hProcess, 9);
        (void)WaitForSingleObject(cp.pi.hProcess, 5000);
        CloseHandle(cp.pi.hProcess);
        cp.pi.hProcess = nullptr;
    }
    if (cp.pi.hThread) {
        CloseHandle(cp.pi.hThread);
        cp.pi.hThread = nullptr;
    }
}

static int child_write_flush_sleep(const std::filesystem::path& filePath) {
    const auto pat = pattern_bytes();

    ipc::physical_core::FileMapper mapper(1);
    std::string path{};
    const auto policy = make_policy(path, filePath, true, false);

    if (mapper.configure_backing_policy(policy).failed()) return 2;
    if (mapper.configure_runtime_capacity(4096).failed()) return 2;
    if (mapper.open().failed()) return 2;

    // Build topology: segmentor + package + one attached segment.
    if (mapper.create_segmentor(1, 0, 4096).failed()) return 2;
    auto* seg = mapper.find_segmentor(1);
    if (seg == nullptr) return 2;
    if (seg->create_package(1).failed()) return 2;
    ipc::physical_core::memory_offset off{};
    if (seg->allocate_segment(1, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 1).failed()) return 2;

    auto* data = mapper.data();
    if (data == nullptr) return 2;
    for (std::size_t i = 0; i < pat.size(); ++i) {
        data[i] = static_cast<ipc::physical_core::file_backing_runtime::byte>(pat[i]);
    }

    if (mapper.flush().failed()) return 2;

    // Signal to parent that flush() returned OK (deterministic "kill after flush" barrier).
    const auto markerPath = filePath.parent_path() / "pause_marker.txt";
    touch_marker_file(markerPath);

    // Sleep until parent kills us (simulated crash without close()).
    Sleep(60 * 1000);
    return 3; // should not reach
}

static int child_write_flush_sleep_persist(const std::filesystem::path& filePath) {
    const auto pat = pattern_bytes();

    ipc::physical_core::FileMapper mapper(1);
    std::string path{};
    const auto policy = make_policy(path, filePath, true, true);

    if (mapper.configure_backing_policy(policy).failed()) return 2;
    if (mapper.configure_runtime_capacity(4096).failed()) return 2;
    if (mapper.open().failed()) return 2;

    // Build topology: segmentor + package + one attached segment.
    if (mapper.create_segmentor(1, 0, 4096).failed()) return 2;
    auto* seg = mapper.find_segmentor(1);
    if (seg == nullptr) return 2;
    if (seg->create_package(1).failed()) return 2;
    ipc::physical_core::memory_offset off{};
    if (seg->allocate_segment(1, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 1).failed()) return 2;

    auto* data = mapper.data();
    if (data == nullptr) return 2;
    for (std::size_t i = 0; i < pat.size(); ++i) {
        data[i] = static_cast<ipc::physical_core::file_backing_runtime::byte>(pat[i]);
    }

    if (mapper.flush().failed()) return 2;

    // Signal to parent that flush() returned OK (deterministic "kill after flush" barrier).
    const auto markerPath = filePath.parent_path() / "pause_marker.txt";
    touch_marker_file(markerPath);

    // Sleep until parent kills us (simulated crash without close()).
    Sleep(60 * 1000);
    return 3; // should not reach
}

static int child_reopen_verify(const std::filesystem::path& filePath, const bool expect_gen2_absent) {
    const auto pat = pattern_bytes();

    ipc::physical_core::FileMapper mapper(1);
    std::string path{};
    const auto policy = make_policy(path, filePath, false, false);

    if (mapper.configure_backing_policy(policy).failed()) return 2;
    if (mapper.configure_runtime_capacity(4096).failed()) return 2;
    if (mapper.open().failed()) return 2;

    // Topology must be restored.
    auto* seg = mapper.find_segmentor(1);
    if (seg == nullptr) return 6;
    auto* pkg = seg->find_package(1);
    if (pkg == nullptr) return 6;
    if (!pkg->contains(1)) return 6;
    auto* s = seg->find_segment(1);
    if (s == nullptr) return 6;
    if (s->attached == 0U) return 6;

    if (expect_gen2_absent)
    {
        if (seg->find_segment(2) != nullptr) return 7;
        if (pkg->contains(2)) return 7;
    }

    auto* data = mapper.data();
    if (data == nullptr) return 2;
    for (std::size_t i = 0; i < pat.size(); ++i) {
        if (static_cast<std::uint8_t>(data[i]) != pat[i]) return 5;
    }

    if (mapper.close().failed()) return 2;
    return 0;
}

static int child_journal_commit_then_abort(const std::filesystem::path& filePath, const std::filesystem::path& markerPath) {
    const auto pat = pattern_bytes();

    ipc::physical_core::FileMapper mapper(1);
    std::string path{};
    const auto policy = make_policy(path, filePath, true, false);

    if (mapper.configure_backing_policy(policy).failed()) return 2;
    if (mapper.configure_runtime_capacity(4096).failed()) return 2;
    if (mapper.open().failed()) return 2;

    // Gen1 topology + bytes.
    if (mapper.create_segmentor(1, 0, 4096).failed()) return 2;
    auto* seg = mapper.find_segmentor(1);
    if (seg == nullptr) return 2;
    if (seg->create_package(1).failed()) return 2;
    ipc::physical_core::memory_offset off{};
    if (seg->allocate_segment(1, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 1).failed()) return 2;

    auto* data = mapper.data();
    if (data == nullptr) return 2;
    for (std::size_t i = 0; i < pat.size(); ++i) {
        data[i] = static_cast<ipc::physical_core::file_backing_runtime::byte>(pat[i]);
    }

    if (mapper.flush().failed()) return 2; // commit generation 1

    // Gen2 change: allocate/attach segment 2.
    if (seg->allocate_segment(2, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 2).failed()) return 2;

    // Enable fault injection: crash mid-commit before footer is written.
    // Use CRT environment APIs so MinGW `getenv()` sees these immediately.
    (void)_putenv_s("SHM_DURABILITY_INJECT", "ABORT_BEFORE_FOOTER");
    (void)_putenv_s("SHM_DURABILITY_MARKER_PATH", markerPath.string().c_str());

    // This call should abort inside file_backing_runtime (simulated crash mid-commit).
    (void)mapper.flush();

    // If not killed, fail.
    return 9;
}

static int child_journal_commit_then_abort_persist(const std::filesystem::path& filePath, const std::filesystem::path& markerPath) {
    const auto pat = pattern_bytes();

    ipc::physical_core::FileMapper mapper(1);
    std::string path{};
    const auto policy = make_policy(path, filePath, true, true);

    if (mapper.configure_backing_policy(policy).failed()) return 2;
    if (mapper.configure_runtime_capacity(4096).failed()) return 2;
    if (mapper.open().failed()) return 2;

    // Gen1 topology + bytes.
    if (mapper.create_segmentor(1, 0, 4096).failed()) return 2;
    auto* seg = mapper.find_segmentor(1);
    if (seg == nullptr) return 2;
    if (seg->create_package(1).failed()) return 2;
    ipc::physical_core::memory_offset off{};
    if (seg->allocate_segment(1, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 1).failed()) return 2;

    auto* data = mapper.data();
    if (data == nullptr) return 2;
    for (std::size_t i = 0; i < pat.size(); ++i) {
        data[i] = static_cast<ipc::physical_core::file_backing_runtime::byte>(pat[i]);
    }

    if (mapper.flush().failed()) return 2; // commit generation 1

    // Gen2 change: allocate/attach segment 2.
    if (seg->allocate_segment(2, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 2).failed()) return 2;

    // Enable fault injection: crash mid-commit before footer is written.
    (void)_putenv_s("SHM_DURABILITY_INJECT", "ABORT_BEFORE_FOOTER");
    (void)_putenv_s("SHM_DURABILITY_MARKER_PATH", markerPath.string().c_str());

    // This call should abort inside file_backing_runtime (simulated crash mid-commit).
    (void)mapper.flush();

    // If not killed, fail.
    return 9;
}

static int child_persist_fail_expected(const std::filesystem::path& filePath) {
    ipc::physical_core::FileMapper mapper(1);
    std::string path{};
    const auto policy = make_policy(path, filePath, true, true);

    if (mapper.configure_backing_policy(policy).failed()) return 2;
    if (mapper.configure_runtime_capacity(4096).failed()) return 2;
    if (mapper.open().failed()) return 2;

    if (mapper.create_segmentor(1, 0, 4096).failed()) return 2;
    auto* seg = mapper.find_segmentor(1);
    if (seg == nullptr) return 2;
    if (seg->create_package(1).failed()) return 2;
    ipc::physical_core::memory_offset off{};
    if (seg->allocate_segment(1, 128, off).failed()) return 2;
    if (seg->attach_segment(1, 1).failed()) return 2;

    // Inject persistence failure only after open (so the handle exists and open path doesn't mask it).
    (void)_putenv_s("SHM_DURABILITY_INJECT", "FAIL_PERSIST");

    const auto fr = mapper.flush();
    // Expect an explicit persistence failure in require_persistence mode.
    if (fr.code != ipc::physical_core::result_code::persistence_unavailable) return 5;
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path out = "Durability_Certification.csv";
    std::filesystem::path summary = "Durability_Summary.csv";
    std::filesystem::path tmp = "_tmp";
    std::string childMode{};
    std::string caseName{"default"};

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--case" && i + 1 < argc) { caseName = argv[++i]; continue; }
        if (a == "--out" && i + 1 < argc) { out = argv[++i]; continue; }
        if (a == "--summary" && i + 1 < argc) { summary = argv[++i]; continue; }
        if (a == "--tmp" && i + 1 < argc) { tmp = argv[++i]; continue; }
        if (a == "--child" && i + 1 < argc) { childMode = argv[++i]; continue; }
    }

    if (!childMode.empty()) {
        // Child entrypoints.
        const auto filePath = tmp / "dur_file_backed.bin";
        const auto markerPath = tmp / "pause_marker.txt";
        if (childMode == "write_flush_sleep") return child_write_flush_sleep(filePath);
        if (childMode == "write_flush_sleep_persist") return child_write_flush_sleep_persist(filePath);
        if (childMode == "reopen_verify") return child_reopen_verify(filePath, false);
        if (childMode == "reopen_verify_gen2_absent") return child_reopen_verify(filePath, true);
        if (childMode == "journal_commit_then_abort") return child_journal_commit_then_abort(filePath, markerPath);
        if (childMode == "journal_commit_then_abort_persist") return child_journal_commit_then_abort_persist(filePath, markerPath);
        if (childMode == "persist_fail_expected") return child_persist_fail_expected(filePath);
        return 2;
    }

    const auto rid = run_id();
    std::vector<row> rows{};

    std::filesystem::create_directories(tmp);
    const auto filePath = tmp / "dur_file_backed.bin";
    (void)std::filesystem::remove(filePath);
    const auto markerPath = tmp / "pause_marker.txt";
    (void)std::filesystem::remove(markerPath);

    const auto exe = get_self_exe_path();

    if (caseName == "journaling")
    {
        // DUR-002: establish gen1, then crash mid-gen2 commit, then verify gen1 restored and gen2 absent.
        {
            const auto cmd = std::string("\"") + exe + "\" --child journal_commit_then_abort --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-002", "commit_gen1", "fail", "child spawn ok", "spawn failed", "CreateProcess failed"});
                write_cert_csv(out, rid, rows);
                write_summary_csv(summary, rid, 1, 0, 1);
                return 2;
            }

            // Wait until marker exists or process exits (abort).
            const DWORD start = GetTickCount();
            while (!std::filesystem::exists(markerPath)) {
                if (wait_exit_code(child.pi.hProcess, 10) != 255) break;
                if (GetTickCount() - start > 5000) break;
                Sleep(20);
            }

            const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
            terminate_child(child);
            // Any non-zero exit code counts as a crash for this test.
            if (code != 0) {
                rows.push_back(row{"DUR-002", "crash_mid_commit", "pass", "process crashed", "crashed", "child exit code=" + std::to_string(code)});
            } else {
                rows.push_back(row{"DUR-002", "crash_mid_commit", "fail", "process crashed", "exit 0", "unexpected clean exit"});
            }
        }

        {
            const auto cmd = std::string("\"") + exe + "\" --child reopen_verify_gen2_absent --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-002", "reopen_verify", "fail", "verify ok", "spawn failed", "CreateProcess failed"});
            } else {
                const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
                terminate_child(child);
                if (code == 0) {
                    rows.push_back(row{"DUR-002", "reopen_verify", "pass", "gen1 restored, gen2 absent", "ok", "ok"});
                } else {
                    rows.push_back(row{"DUR-002", "reopen_verify", "fail", "gen1 restored, gen2 absent", reopen_actual_from_exit_code(code), "child exit code=" + std::to_string(code)});
                }
            }
        }
    }
    else if (caseName == "persistence_flush")
    {
        // DUR-004: require_persistence mode flush must survive crash/kill after flush.
        {
            const auto cmd = std::string("\"") + exe + "\" --child write_flush_sleep_persist --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-004", "write_flush", "fail", "child spawn ok", "spawn failed", "CreateProcess failed"});
                write_cert_csv(out, rid, rows);
                write_summary_csv(summary, rid, 1, 0, 1);
                return 2;
            }

            const bool markerOk = wait_for_marker(markerPath, 10 * 1000);
            if (!markerOk) {
                terminate_child(child);
                rows.push_back(row{"DUR-004", "write_flush", "fail", "flush returns OK (marker created)", "marker missing", "child did not confirm flush completion"});
                write_cert_csv(out, rid, rows);
                write_summary_csv(summary, rid, static_cast<int>(rows.size()), 0, static_cast<int>(rows.size()));
                return 2;
            }

            rows.push_back(row{"DUR-004", "write_flush", "pass", "flush returns OK", "marker created", "child reported flush completion"});
            terminate_child(child);
            rows.push_back(row{"DUR-004", "crash_kill", "pass", "process terminated", "terminated", "killed after flush (require_persistence=1)"});
        }

        {
            const auto cmd = std::string("\"") + exe + "\" --child reopen_verify --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-004", "reopen_verify", "fail", "verify ok", "spawn failed", "CreateProcess failed"});
            } else {
                const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
                terminate_child(child);
                if (code == 0) {
                    rows.push_back(row{"DUR-004", "reopen_verify", "pass", "pattern matches", "pattern matches", "ok"});
                } else {
                    rows.push_back(row{"DUR-004", "reopen_verify", "fail", "pattern matches", reopen_actual_from_exit_code(code), "child exit code=" + std::to_string(code)});
                }
            }
        }
    }
    else if (caseName == "persistence_journaling")
    {
        // DUR-005: require_persistence mode journaling must keep last committed generation after crash mid-commit.
        {
            const auto cmd = std::string("\"") + exe + "\" --child journal_commit_then_abort_persist --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-005", "commit_gen1", "fail", "child spawn ok", "spawn failed", "CreateProcess failed"});
                write_cert_csv(out, rid, rows);
                write_summary_csv(summary, rid, 1, 0, 1);
                return 2;
            }

            const DWORD start = GetTickCount();
            while (!std::filesystem::exists(markerPath)) {
                if (wait_exit_code(child.pi.hProcess, 10) != 255) break;
                if (GetTickCount() - start > 5000) break;
                Sleep(20);
            }

            const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
            terminate_child(child);
            if (code != 0) {
                rows.push_back(row{"DUR-005", "crash_mid_commit", "pass", "process crashed", "crashed", "child exit code=" + std::to_string(code)});
            } else {
                rows.push_back(row{"DUR-005", "crash_mid_commit", "fail", "process crashed", "exit 0", "unexpected clean exit"});
            }
        }

        {
            const auto cmd = std::string("\"") + exe + "\" --child reopen_verify_gen2_absent --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-005", "reopen_verify", "fail", "verify ok", "spawn failed", "CreateProcess failed"});
            } else {
                const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
                terminate_child(child);
                if (code == 0) {
                    rows.push_back(row{"DUR-005", "reopen_verify", "pass", "gen1 restored, gen2 absent", "ok", "ok"});
                } else {
                    rows.push_back(row{"DUR-005", "reopen_verify", "fail", "gen1 restored, gen2 absent", reopen_actual_from_exit_code(code), "child exit code=" + std::to_string(code)});
                }
            }
        }
    }
    else if (caseName == "persist_fail")
    {
        // DUR-003: require_persistence mode must fail deterministically when FlushFileBuffers cannot be satisfied.
        {
            const auto cmd = std::string("\"") + exe + "\" --child persist_fail_expected --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-003", "persist_fail", "fail", "child spawn ok", "spawn failed", "CreateProcess failed"});
            } else {
                const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
                terminate_child(child);
                if (code == 0) {
                    rows.push_back(row{"DUR-003", "persist_fail", "pass", "flush fails with persistence_unavailable", "persistence_unavailable", "ok"});
                } else {
                    rows.push_back(row{"DUR-003", "persist_fail", "fail", "flush fails with persistence_unavailable", "unexpected", "child exit code=" + std::to_string(code)});
                }
            }
        }
    }
    else
    {
        // DUR-001: child writes + flushes then sleeps; parent kills it (simulated crash), then reopen verify.
        {
            const auto cmd = std::string("\"") + exe + "\" --child write_flush_sleep --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-001", "write_flush", "fail", "child spawn ok", "spawn failed", "CreateProcess failed"});
                write_cert_csv(out, rid, rows);
                write_summary_csv(summary, rid, 1, 0, 1);
                return 2;
            }

            const bool markerOk = wait_for_marker(markerPath, 10 * 1000);
            if (!markerOk) {
                terminate_child(child);
                rows.push_back(row{"DUR-001", "write_flush", "fail", "flush returns OK (marker created)", "marker missing", "child did not confirm flush completion"});
                write_cert_csv(out, rid, rows);
                write_summary_csv(summary, rid, static_cast<int>(rows.size()), 0, static_cast<int>(rows.size()));
                return 2;
            }

            rows.push_back(row{"DUR-001", "write_flush", "pass", "flush returns OK", "marker created", "child reported flush completion"});

            // Kill (crash simulation).
            terminate_child(child);
            rows.push_back(row{"DUR-001", "crash_kill", "pass", "process terminated", "terminated", "killed after flush"});
        }

        {
            const auto cmd = std::string("\"") + exe + "\" --child reopen_verify --tmp \"" + tmp.string() + "\"";
            auto child = spawn_child(exe, cmd);
            if (child.pi.hProcess == nullptr) {
                rows.push_back(row{"DUR-001", "reopen_verify", "fail", "verify ok", "spawn failed", "CreateProcess failed"});
            } else {
                const int code = wait_exit_code(child.pi.hProcess, 10 * 1000);
                terminate_child(child);
                if (code == 0) {
                    rows.push_back(row{"DUR-001", "reopen_verify", "pass", "pattern matches", "pattern matches", "ok"});
                } else {
                    rows.push_back(row{"DUR-001", "reopen_verify", "fail", "pattern matches", reopen_actual_from_exit_code(code), "child exit code=" + std::to_string(code)});
                }
            }
        }
    }

    int pass = 0;
    int fail = 0;
    for (const auto& r : rows) (r.status == "pass") ? ++pass : ++fail;
    write_cert_csv(out, rid, rows);
    write_summary_csv(summary, rid, static_cast<int>(rows.size()), pass, fail);
    return (fail == 0) ? 0 : 2;
}
