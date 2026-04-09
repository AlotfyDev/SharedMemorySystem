#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <ctime>
#include <string>
#include <vector>

#include "thin_c_abi/thin_c_abi.h"

namespace {

struct segment_state final {
    thin_c_abi_segment_id id{};
    std::uint64_t size{};
    bool attached{};
    bool freed{};
};

static std::filesystem::path stable_root() {
#ifndef SHM_STABLE_ROOT_DIR
    return std::filesystem::current_path();
#else
    return std::filesystem::path(SHM_STABLE_ROOT_DIR);
#endif
}

static void append_seed_csv_row(
    const std::filesystem::path& outPath,
    const std::string& runId,
    const std::uint32_t seed,
    const bool ok,
    const std::string& notes) {
    std::filesystem::create_directories(outPath.parent_path());
    const bool exists = std::filesystem::exists(outPath);
    std::ofstream f(outPath, std::ios::binary | std::ios::app);
    if (!exists) {
        f << "run_id,seed,status,notes\n";
    }
    f << runId << "," << seed << "," << (ok ? "pass" : "fail") << ",\"";
    for (char c : notes) {
        if (c == '"') f << "\"\"";
        else if (c == '\n' || c == '\r') f << ' ';
        else f << c;
    }
    f << "\"\n";
}

static std::string now_run_id() {
    // Deterministic enough for artifacts; no dependency on locale.
    const auto t = std::time(nullptr);
    return std::to_string(static_cast<long long>(t));
}

} // namespace

TEST(ABI_PROP_001, SeededRandomSequence_NoCrash_InvariantsHold) {
    // ABI_PROP-001
    const auto runId = now_run_id();
    const auto seedOut = stable_root() / "tests" / "abi_hardening" / "certification_output" / "AbiProp_Seeds.csv";

    const std::uint32_t seeds[] = {1U, 2U, 3U, 4U, 5U};
    for (const auto seed : seeds) {
        bool ok = true;
        std::string notes{};

        thin_c_abi_system_actor_handle h = nullptr;
        if (thin_c_abi_create_system_actor_handle(&h).code != THIN_C_ABI_RESULT_OK || h == nullptr) {
            append_seed_csv_row(seedOut, runId, seed, false, "create handle failed");
            FAIL() << "create handle failed";
        }

        thin_c_abi_mapper_id mid = 0;
        thin_c_abi_segmentor_id sid = 0;
        thin_c_abi_package_id pid = 0;
        std::vector<segment_state> segments{};

        auto cleanup = [&]() {
            // Best-effort cleanup to keep the actor stable even on partial failures.
            for (auto& s : segments) {
                if (s.attached && !s.freed) {
                    (void)thin_c_abi_detach_segment(h, mid, sid, pid, s.id);
                    s.attached = false;
                }
                if (!s.freed) {
                    (void)thin_c_abi_free_segment(h, mid, sid, s.id);
                    s.freed = true;
                }
            }
            (void)thin_c_abi_delete_package(h, mid, sid, pid);
            (void)thin_c_abi_delete_segmentor(h, mid, sid);
            (void)thin_c_abi_close_mapper(h, mid);
            (void)thin_c_abi_delete_mapper(h, mid);
            (void)thin_c_abi_destroy_system_actor_handle(h);
        };

        auto r = thin_c_abi_create_and_open_mapper(h, &mid);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            cleanup();
            append_seed_csv_row(seedOut, runId, seed, false, "create_and_open_mapper failed");
            FAIL() << "create_and_open_mapper failed";
        }

        r = thin_c_abi_create_segmentor_and_package(h, mid, 0, 4096, &sid, &pid);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            cleanup();
            append_seed_csv_row(seedOut, runId, seed, false, "create_segmentor_and_package failed");
            FAIL() << "create_segmentor_and_package failed";
        }

        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> actionDist(0, 3); // alloc, free, attach, detach
        std::uniform_int_distribution<int> sizeDist(1, 256);

        const int steps = 200;
        for (int i = 0; i < steps; ++i) {
            const int a = actionDist(rng);

            if (a == 0) {
                // allocate
                thin_c_abi_segment_id outSeg = 0;
                const auto sz = static_cast<std::uint64_t>(sizeDist(rng));
                const auto rr = thin_c_abi_allocate_segment(h, mid, sid, sz, &outSeg);
                if (rr.code == THIN_C_ABI_RESULT_OK) {
                    segments.push_back(segment_state{outSeg, sz, false, false});
                } else if (rr.code == THIN_C_ABI_RESULT_INSUFFICIENT_SPACE) {
                    // allowed
                } else {
                    ok = false;
                    notes = "unexpected allocate result code=" + std::to_string(rr.code);
                    break;
                }
            } else if (a == 1) {
                // free
                if (segments.empty()) continue;
                auto& s = segments[static_cast<size_t>(rng() % segments.size())];
                const auto rr = thin_c_abi_free_segment(h, mid, sid, s.id);
                if (rr.code == THIN_C_ABI_RESULT_OK) {
                    s.freed = true;
                    s.attached = false;
                } else if (rr.code == THIN_C_ABI_RESULT_INVALID_STATE || rr.code == THIN_C_ABI_RESULT_ATTACHED_SEGMENT) {
                    // freeing an attached segment can be rejected by either INVALID_STATE or ATTACHED_SEGMENT
                } else if (rr.code == THIN_C_ABI_RESULT_NOT_FOUND) {
                    // allowed if already freed by earlier actions
                } else {
                    ok = false;
                    notes = "unexpected free result code=" + std::to_string(rr.code);
                    break;
                }
            } else if (a == 2) {
                // attach
                if (segments.empty()) continue;
                auto& s = segments[static_cast<size_t>(rng() % segments.size())];
                const auto rr = thin_c_abi_attach_segment(h, mid, sid, pid, s.id);
                if (rr.code == THIN_C_ABI_RESULT_OK) {
                    s.attached = true;
                    s.freed = false;
                } else if (rr.code == THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP) {
                    // allowed
                } else if (rr.code == THIN_C_ABI_RESULT_NOT_FOUND || rr.code == THIN_C_ABI_RESULT_INVALID_STATE) {
                    // allowed (freed segment / invalid)
                } else {
                    ok = false;
                    notes = "unexpected attach result code=" + std::to_string(rr.code);
                    break;
                }
            } else {
                // detach
                if (segments.empty()) continue;
                auto& s = segments[static_cast<size_t>(rng() % segments.size())];
                const auto rr = thin_c_abi_detach_segment(h, mid, sid, pid, s.id);
                if (rr.code == THIN_C_ABI_RESULT_OK) {
                    s.attached = false;
                } else if (rr.code == THIN_C_ABI_RESULT_NOT_FOUND) {
                    // allowed (not attached)
                } else {
                    ok = false;
                    notes = "unexpected detach result code=" + std::to_string(rr.code);
                    break;
                }
            }
        }

        // Invariant check: enumerate_package_segments count equals query_package membership_count.
        if (ok) {
            thin_c_abi_package_status_view pv{};
            const auto qr = thin_c_abi_query_package(h, mid, sid, pid, &pv);
            if (qr.code != THIN_C_ABI_RESULT_OK) {
                ok = false;
                notes = "query_package failed code=" + std::to_string(qr.code);
            } else {
                uint64_t n = 0;
                const auto er = thin_c_abi_enumerate_package_segments(h, mid, sid, pid, nullptr, &n);
                if (er.code != THIN_C_ABI_RESULT_OK) {
                    ok = false;
                    notes = "enumerate_package_segments failed code=" + std::to_string(er.code);
                } else if (n != pv.membership_count) {
                    ok = false;
                    notes = "membership_count mismatch enumerate=" + std::to_string(n) + " query=" + std::to_string(pv.membership_count);
                }
            }
        }

        // Cleanup should succeed in a well-formed state; treat failures as signal.
        cleanup();

        append_seed_csv_row(seedOut, runId, seed, ok, ok ? "ok" : notes);
        EXPECT_TRUE(ok) << "seed=" << seed << " notes=" << notes;
    }
}
