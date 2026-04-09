#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>
#include <chrono>
#include <iostream>

#include "thin_c_abi/thin_c_abi.h"

namespace {

static std::string utc_now_iso() {
    const auto t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[64]{};
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ",
                  tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                  tm.tm_hour, tm.tm_min, tm.tm_sec);
    return buf;
}

static std::string run_id() { return utc_now_iso(); }

struct row final {
    std::string test_id{};
    std::string status{};
    std::string expected{};
    std::string actual{};
    std::string notes{};
};

static void csv_escape_append(std::ostream& os, const std::string& s) {
    os << "\"";
    for (char c : s) {
        if (c == '"') os << "\"\"";
        else if (c == '\n' || c == '\r') os << ' ';
        else os << c;
    }
    os << "\"";
}

static void write_cert_csv(const std::filesystem::path& out, const std::string& rid, const std::vector<row>& rows) {
    std::filesystem::create_directories(out.parent_path());
    std::ofstream f(out, std::ios::binary);
    f << "generated_utc,run_id,test_id,status,expected,actual,notes\n";
    const auto gen = utc_now_iso();
    for (const auto& r : rows) {
        f << gen << "," << rid << "," << r.test_id << "," << r.status << ",";
        csv_escape_append(f, r.expected);
        f << ",";
        csv_escape_append(f, r.actual);
        f << ",";
        csv_escape_append(f, r.notes);
        f << "\n";
    }
}

static void write_summary_csv(const std::filesystem::path& out, const std::string& rid, int total, int pass, int fail) {
    std::filesystem::create_directories(out.parent_path());
    std::ofstream f(out, std::ios::binary);
    f << "generated_utc,run_id,total,pass,fail,overall_status\n";
    const auto gen = utc_now_iso();
    f << gen << "," << rid << "," << total << "," << pass << "," << fail << "," << (fail == 0 ? "pass" : "fail") << "\n";
}

static bool is_valid_result_code(std::uint32_t c) {
    switch (c) {
        case THIN_C_ABI_RESULT_OK:
        case THIN_C_ABI_RESULT_NOT_FOUND:
        case THIN_C_ABI_RESULT_ALREADY_EXISTS:
        case THIN_C_ABI_RESULT_INVALID_ARGUMENT:
        case THIN_C_ABI_RESULT_INVALID_STATE:
        case THIN_C_ABI_RESULT_INSUFFICIENT_SPACE:
        case THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP:
        case THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN:
        case THIN_C_ABI_RESULT_MAPPER_UNAVAILABLE:
        case THIN_C_ABI_RESULT_BACKING_UNAVAILABLE:
        case THIN_C_ABI_RESULT_ACCESS_NOT_READY:
        case THIN_C_ABI_RESULT_PATH_INVALID:
        case THIN_C_ABI_RESULT_IO_FAILURE:
        case THIN_C_ABI_RESULT_PERSISTENCE_UNAVAILABLE:
        case THIN_C_ABI_RESULT_ATTACHED_SEGMENT:
        case THIN_C_ABI_RESULT_NOT_IMPLEMENTED:
            return true;
        default:
            return false;
    }
}

static bool step_sequence(std::mt19937& rng, std::string& notes) {
    thin_c_abi_system_actor_handle h = nullptr;
    auto rr = thin_c_abi_create_system_actor_handle(&h);
    if (rr.code != THIN_C_ABI_RESULT_OK || h == nullptr) {
        notes = "create_system_actor_handle failed code=" + std::to_string(rr.code);
        return false;
    }

    thin_c_abi_mapper_id mid = 0;
    thin_c_abi_segmentor_id sid = 0;
    thin_c_abi_package_id pid = 0;
    std::vector<thin_c_abi_segment_id> segs{};

    auto cleanup = [&]() {
        for (auto s : segs) {
            (void)thin_c_abi_detach_segment(h, mid, sid, pid, s);
            (void)thin_c_abi_free_segment(h, mid, sid, s);
        }
        (void)thin_c_abi_delete_package(h, mid, sid, pid);
        (void)thin_c_abi_delete_segmentor(h, mid, sid);
        (void)thin_c_abi_close_mapper(h, mid);
        (void)thin_c_abi_delete_mapper(h, mid);
        (void)thin_c_abi_destroy_system_actor_handle(h);
    };

    // Open a valid stack once to give us real IDs.
    rr = thin_c_abi_create_and_open_mapper(h, &mid);
    if (rr.code != THIN_C_ABI_RESULT_OK) { cleanup(); notes = "create_and_open_mapper failed code=" + std::to_string(rr.code); return false; }
    rr = thin_c_abi_create_segmentor_and_package(h, mid, 0, 4096, &sid, &pid);
    if (rr.code != THIN_C_ABI_RESULT_OK) { cleanup(); notes = "create_segmentor_and_package failed code=" + std::to_string(rr.code); return false; }

    std::uniform_int_distribution<int> opDist(0, 11);
    std::uniform_int_distribution<int> sizeDist(0, 512);
    std::uniform_int_distribution<int> idNoise(0, 1000);

    const int steps = 500;
    for (int i = 0; i < steps; ++i) {
        const int op = opDist(rng);

        // Mix valid and invalid ids deliberately.
        const auto mid2 = (idNoise(rng) < 50) ? static_cast<thin_c_abi_mapper_id>(9999) : mid;
        const auto sid2 = (idNoise(rng) < 50) ? static_cast<thin_c_abi_segmentor_id>(9999) : sid;
        const auto pid2 = (idNoise(rng) < 50) ? static_cast<thin_c_abi_package_id>(9999) : pid;

        thin_c_abi_result r{};
        switch (op) {
            case 0: {
                thin_c_abi_mapper_id tmp = 0;
                r = thin_c_abi_create_mapper(h, &tmp);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from create_mapper"; cleanup(); return false; }
                break;
            }
            case 1: {
                r = thin_c_abi_open_mapper(h, mid2);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from open_mapper"; cleanup(); return false; }
                break;
            }
            case 2: {
                r = thin_c_abi_close_mapper(h, mid2);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from close_mapper"; cleanup(); return false; }
                break;
            }
            case 3: {
                r = thin_c_abi_query_mapper_access_readiness(h, mid2, nullptr);
                if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) { notes = "query_mapper_access_readiness(null out) must be invalid_argument"; cleanup(); return false; }
                break;
            }
            case 4: {
                thin_c_abi_segment_id outSeg = 0;
                const auto sz = static_cast<std::uint64_t>(sizeDist(rng));
                r = thin_c_abi_allocate_segment(h, mid2, sid2, sz, &outSeg);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from allocate_segment"; cleanup(); return false; }
                if (r.code == THIN_C_ABI_RESULT_OK) { segs.push_back(outSeg); }
                break;
            }
            case 5: {
                const thin_c_abi_segment_id s = segs.empty() ? static_cast<thin_c_abi_segment_id>(9999) : segs[static_cast<size_t>(rng() % segs.size())];
                r = thin_c_abi_free_segment(h, mid2, sid2, s);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from free_segment"; cleanup(); return false; }
                break;
            }
            case 6: {
                const thin_c_abi_segment_id s = segs.empty() ? static_cast<thin_c_abi_segment_id>(9999) : segs[static_cast<size_t>(rng() % segs.size())];
                r = thin_c_abi_attach_segment(h, mid2, sid2, pid2, s);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from attach_segment"; cleanup(); return false; }
                break;
            }
            case 7: {
                const thin_c_abi_segment_id s = segs.empty() ? static_cast<thin_c_abi_segment_id>(9999) : segs[static_cast<size_t>(rng() % segs.size())];
                r = thin_c_abi_detach_segment(h, mid2, sid2, pid2, s);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from detach_segment"; cleanup(); return false; }
                break;
            }
            case 8: {
                uint64_t n = 0;
                r = thin_c_abi_enumerate_segments_get_count(h, mid2, sid2, &n);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from enumerate_segments_get_count"; cleanup(); return false; }
                break;
            }
            case 9: {
                // Invalid enum values must be rejected deterministically.
                r = thin_c_abi_configure_mapper_backing_mode(h, mid, static_cast<thin_c_abi_backing_mode>(999));
                if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) { notes = "configure_mapper_backing_mode(999) must be invalid_argument"; cleanup(); return false; }
                break;
            }
            case 10: {
                thin_c_abi_package_status_view pv{};
                r = thin_c_abi_query_package(h, mid2, sid2, pid2, &pv);
                if (!is_valid_result_code(r.code)) { notes = "invalid result code from query_package"; cleanup(); return false; }
                break;
            }
            default: {
                // Enumeration buffer contract: (buffer=null,count!=null) returns OK and sets required count.
                uint64_t n = 0;
                r = thin_c_abi_enumerate_segments(h, mid2, sid2, nullptr, &n);
                if (r.code != THIN_C_ABI_RESULT_OK && r.code != THIN_C_ABI_RESULT_NOT_FOUND) {
                    notes = "enumerate_segments(null buffer) must be ok/not_found";
                    cleanup();
                    return false;
                }
                break;
            }
        }

        // Additional invariant: returned codes must always be in the known enum set.
        if (!is_valid_result_code(r.code)) {
            notes = "ABI returned unknown result code=" + std::to_string(r.code);
            cleanup();
            return false;
        }
    }

    cleanup();
    notes = "ok";
    return true;
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path out = "AbiCampaign_Certification.csv";
    std::filesystem::path summary = "AbiCampaign_Summary.csv";
    int seconds = 5;
    int seeds = 10;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) { out = argv[++i]; continue; }
        if (a == "--summary" && i + 1 < argc) { summary = argv[++i]; continue; }
        if (a == "--seconds" && i + 1 < argc) { seconds = std::stoi(argv[++i]); continue; }
        if (a == "--seeds" && i + 1 < argc) { seeds = std::stoi(argv[++i]); continue; }
    }

    const auto rid = run_id();
    std::vector<row> rows{};

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
    int pass = 0;
    int fail = 0;

    for (int s = 1; s <= seeds; ++s) {
        if (std::chrono::steady_clock::now() > deadline) break;

        std::mt19937 rng(static_cast<std::uint32_t>(s));
        std::string notes{};
        const bool ok = step_sequence(rng, notes);

        row r{};
        r.test_id = "ABI_CAMPAIGN_001.seed_" + std::to_string(s);
        r.status = ok ? "pass" : "fail";
        r.expected = "no crash; deterministic result codes; enum validation holds";
        r.actual = ok ? "ok" : "fail";
        r.notes = notes;
        rows.push_back(r);
        ok ? ++pass : ++fail;
    }

    write_cert_csv(out, rid, rows);
    write_summary_csv(summary, rid, static_cast<int>(rows.size()), pass, fail);
    return (fail == 0) ? 0 : 2;
}
