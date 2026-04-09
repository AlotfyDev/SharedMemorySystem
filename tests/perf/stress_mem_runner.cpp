#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <vector>
#include <ctime>

#include "segmentor.hpp"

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

static bool segments_non_overlapping(ipc::physical_core::Segmentor& seg) {
    auto ids = seg.segment_ids();
    struct span { std::uint64_t off; std::uint64_t size; };
    std::vector<span> spans{};
    spans.reserve(ids.size());
    for (auto id : ids) {
        auto* s = seg.find_segment(id);
        if (s == nullptr) return false;
        spans.push_back(span{static_cast<std::uint64_t>(s->offset), static_cast<std::uint64_t>(s->size)});
    }
    std::sort(spans.begin(), spans.end(), [](const span& a, const span& b) { return a.off < b.off; });
    for (std::size_t i = 1; i < spans.size(); ++i) {
        const auto prev_end = spans[i - 1].off + spans[i - 1].size;
        if (prev_end > spans[i].off) return false;
    }
    return true;
}

static bool package_membership_consistent(ipc::physical_core::Segmentor& seg, ipc::physical_core::package_id pid) {
    auto* pkg = seg.find_package(pid);
    if (pkg == nullptr) return false;
    for (auto sid : pkg->segment_ids()) {
        auto* s = seg.find_segment(sid);
        if (s == nullptr) return false;
        if (s->attached == 0U) return false;
    }
    return true;
}

static void write_summary_csv(
    const std::filesystem::path& out,
    const std::string& runId,
    const bool pass,
    const std::uint64_t steps,
    const std::uint64_t peakSegments,
    const std::uint64_t peakMembership,
    const std::string& notes) {
    std::filesystem::create_directories(out.parent_path());
    std::ofstream f(out, std::ios::binary);
    f << "generated_utc,run_id,total_steps,peak_segments,peak_membership,overall_status,notes\n";
    f << utc_now_iso() << "," << runId << "," << steps << "," << peakSegments << "," << peakMembership << ","
      << (pass ? "pass" : "fail") << ",\"";
    for (char c : notes) {
        if (c == '"') f << "\"\"";
        else if (c == '\n' || c == '\r') f << ' ';
        else f << c;
    }
    f << "\"\n";
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path out = "StressMem_Summary.csv";
    std::uint32_t seed = 1;
    std::uint64_t steps = 20000;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) { out = argv[++i]; continue; }
        if (a == "--seed" && i + 1 < argc) { seed = static_cast<std::uint32_t>(std::stoul(argv[++i])); continue; }
        if (a == "--steps" && i + 1 < argc) { steps = static_cast<std::uint64_t>(std::stoull(argv[++i])); continue; }
    }

    const auto runId = utc_now_iso();
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> actionDist(0, 3); // alloc/free/attach/detach
    std::uniform_int_distribution<int> sizeDist(1, 512);

    // Direct segmentor stress (L0/L1 internals). No concurrency assumption required.
    ipc::physical_core::Segmentor seg(/*id*/ 1, /*base_offset*/ 0, /*capacity*/ 64 * 1024);
    constexpr ipc::physical_core::package_id pid = 1;
    (void)seg.create_package(pid);

    std::vector<ipc::physical_core::segment_id> segIds{};
    segIds.reserve(2048);
    ipc::physical_core::segment_id nextSegId = 1;

    std::uint64_t peakSegments = 0;
    std::uint64_t peakMembership = 0;
    bool pass = true;
    std::string notes{};

    for (std::uint64_t i = 0; i < steps; ++i) {
        const int a = actionDist(rng);

        if (a == 0) {
            // allocate
            ipc::physical_core::memory_offset off{};
            const auto sz = static_cast<ipc::physical_core::memory_size>(sizeDist(rng));
            const auto r = seg.allocate_segment(nextSegId, sz, off);
            if (r.ok()) {
                segIds.push_back(nextSegId);
                ++nextSegId;
            }
        } else if (a == 1) {
            // free
            if (segIds.empty()) continue;
            const auto idx = static_cast<std::size_t>(rng() % segIds.size());
            const auto sid = segIds[idx];
            const auto r = seg.free_segment(sid);
            if (r.ok()) {
                segIds.erase(segIds.begin() + static_cast<std::ptrdiff_t>(idx));
            }
        } else if (a == 2) {
            // attach
            if (segIds.empty()) continue;
            const auto sid = segIds[static_cast<std::size_t>(rng() % segIds.size())];
            (void)seg.attach_segment(pid, sid);
        } else {
            // detach
            if (segIds.empty()) continue;
            const auto sid = segIds[static_cast<std::size_t>(rng() % segIds.size())];
            (void)seg.detach_segment(pid, sid);
        }

        // Invariants every 200 ops to keep runtime bounded.
        if ((i % 200) == 0) {
            if (!segments_non_overlapping(seg)) {
                pass = false;
                notes = "segments overlap detected";
                break;
            }
            if (!package_membership_consistent(seg, pid)) {
                pass = false;
                notes = "package membership inconsistent";
                break;
            }
        }

        peakSegments = std::max<std::uint64_t>(peakSegments, static_cast<std::uint64_t>(seg.segment_ids().size()));
        peakMembership = std::max<std::uint64_t>(peakMembership, static_cast<std::uint64_t>(seg.package_segment_ids(pid).size()));
    }

    write_summary_csv(out, runId, pass, steps, peakSegments, peakMembership, pass ? "ok" : notes);
    return pass ? 0 : 2;
}
