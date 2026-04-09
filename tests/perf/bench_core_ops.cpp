#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <ctime>

#include "thin_c_abi/thin_c_abi.h"

namespace {

using steady_clock_t = std::chrono::steady_clock;

struct thresholds final {
    std::map<std::string, std::uint64_t> p95_us{};
    std::map<std::string, std::uint64_t> p99_us{};
};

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

static std::string run_id() {
    return utc_now_iso();
}

static thresholds read_thresholds_csv(const std::filesystem::path& p) {
    thresholds t{};
    std::ifstream f(p);
    if (!f) return t;
    std::string line{};
    bool first = true;
    while (std::getline(f, line)) {
        if (first) { first = false; continue; }
        if (line.empty()) continue;
        // op,p95_us,p99_us
        const auto c1 = line.find(',');
        const auto c2 = (c1 == std::string::npos) ? std::string::npos : line.find(',', c1 + 1);
        if (c1 == std::string::npos || c2 == std::string::npos) continue;
        const auto op = line.substr(0, c1);
        const auto p95s = line.substr(c1 + 1, c2 - (c1 + 1));
        const auto p99s = line.substr(c2 + 1);
        try {
            t.p95_us[op] = static_cast<std::uint64_t>(std::stoull(p95s));
            t.p99_us[op] = static_cast<std::uint64_t>(std::stoull(p99s));
        } catch (...) {
            // ignore parse failures
        }
    }
    return t;
}

static std::uint64_t percentile_us(std::vector<std::uint64_t>& v, const double q01) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const double pos = q01 * static_cast<double>(v.size() - 1);
    const auto idx = static_cast<std::size_t>(pos);
    return v[idx];
}

struct stat_row final {
    std::string op{};
    std::uint64_t iters{};
    std::uint64_t p50{};
    std::uint64_t p95{};
    std::uint64_t p99{};
    std::uint64_t max{};
};

static bool write_csv(const std::filesystem::path& out, const std::string& runId, const std::vector<stat_row>& rows) {
    std::filesystem::create_directories(out.parent_path());
    std::ofstream f(out, std::ios::binary);
    if (!f) return false;
    f << "generated_utc,run_id,op,iterations,p50_us,p95_us,p99_us,max_us\n";
    const auto gen = utc_now_iso();
    for (const auto& r : rows) {
        f << gen << "," << runId << "," << r.op << "," << r.iters << ","
          << r.p50 << "," << r.p95 << "," << r.p99 << "," << r.max << "\n";
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    std::filesystem::path out = "Perf_Summary.csv";
    std::filesystem::path thr = "";
    std::uint64_t iters = 2000;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) { out = argv[++i]; continue; }
        if (a == "--thresholds" && i + 1 < argc) { thr = argv[++i]; continue; }
        if (a == "--iters" && i + 1 < argc) { iters = static_cast<std::uint64_t>(std::stoull(argv[++i])); continue; }
    }

    const auto runId = run_id();
    const auto th = thr.empty() ? thresholds{} : read_thresholds_csv(thr);

    thin_c_abi_system_actor_handle h = nullptr;
    if (thin_c_abi_create_system_actor_handle(&h).code != THIN_C_ABI_RESULT_OK || h == nullptr) {
        std::cerr << "create_system_actor_handle failed\n";
        return 2;
    }

    thin_c_abi_mapper_id mid = 0;
    if (thin_c_abi_create_and_open_mapper(h, &mid).code != THIN_C_ABI_RESULT_OK) {
        (void)thin_c_abi_destroy_system_actor_handle(h);
        std::cerr << "create_and_open_mapper failed\n";
        return 2;
    }

    thin_c_abi_segmentor_id sid = 0;
    thin_c_abi_package_id pid = 0;
    if (thin_c_abi_create_segmentor_and_package(h, mid, 0, 1024 * 1024, &sid, &pid).code != THIN_C_ABI_RESULT_OK) {
        (void)thin_c_abi_destroy_system_actor_handle(h);
        std::cerr << "create_segmentor_and_package failed\n";
        return 2;
    }

    std::vector<stat_row> rows{};

    // Op: allocate + attach + detach + free
    {
        std::vector<std::uint64_t> samples{};
        samples.reserve(static_cast<std::size_t>(iters));
        std::uint64_t maxv = 0;
        for (std::uint64_t i = 0; i < iters; ++i) {
            const auto t0 = steady_clock_t::now();

            thin_c_abi_segment_id seg = 0;
            if (thin_c_abi_allocate_segment_and_attach(h, mid, sid, pid, 64, &seg).code != THIN_C_ABI_RESULT_OK) {
                std::cerr << "allocate_segment_and_attach failed\n";
                return 2;
            }
            if (thin_c_abi_detach_segment_and_free(h, mid, sid, pid, seg).code != THIN_C_ABI_RESULT_OK) {
                std::cerr << "detach_segment_and_free failed\n";
                return 2;
            }

            const auto t1 = steady_clock_t::now();
            const auto us = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count());
            samples.push_back(us);
            maxv = std::max(maxv, us);
        }
        auto tmp = samples;
        const auto p50 = percentile_us(tmp, 0.50);
        tmp = samples;
        const auto p95 = percentile_us(tmp, 0.95);
        tmp = samples;
        const auto p99 = percentile_us(tmp, 0.99);
        rows.push_back(stat_row{"allocate_attach_detach_free", iters, p50, p95, p99, maxv});
    }

    // Op: queries + enumeration (no allocations)
    {
        std::vector<std::uint64_t> samples{};
        samples.reserve(static_cast<std::size_t>(iters));
        std::uint64_t maxv = 0;
        for (std::uint64_t i = 0; i < iters; ++i) {
            const auto t0 = steady_clock_t::now();

            thin_c_abi_mapper_status_view mv{};
            (void)thin_c_abi_query_mapper_state(h, mid, &mv);

            thin_c_abi_access_readiness_view rv{};
            (void)thin_c_abi_query_mapper_access_readiness(h, mid, &rv);

            uint64_t count = 0;
            (void)thin_c_abi_enumerate_segments_get_count(h, mid, sid, &count);
            (void)thin_c_abi_enumerate_packages_get_count(h, mid, sid, &count);

            const auto t1 = steady_clock_t::now();
            const auto us = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count());
            samples.push_back(us);
            maxv = std::max(maxv, us);
        }
        auto tmp = samples;
        const auto p50 = percentile_us(tmp, 0.50);
        tmp = samples;
        const auto p95 = percentile_us(tmp, 0.95);
        tmp = samples;
        const auto p99 = percentile_us(tmp, 0.99);
        rows.push_back(stat_row{"query_and_enumerate", iters, p50, p95, p99, maxv});
    }

    // Gate: enforce thresholds when present.
    bool pass = true;
    std::string failMsg{};
    for (const auto& r : rows) {
        const auto it95 = th.p95_us.find(r.op);
        const auto it99 = th.p99_us.find(r.op);
        if (it95 != th.p95_us.end() && it95->second > 0 && r.p95 > it95->second) {
            pass = false;
            failMsg += "p95 threshold exceeded for op=" + r.op + " ";
        }
        if (it99 != th.p99_us.end() && it99->second > 0 && r.p99 > it99->second) {
            pass = false;
            failMsg += "p99 threshold exceeded for op=" + r.op + " ";
        }
    }

    if (!write_csv(out, runId, rows)) {
        std::cerr << "failed to write csv\n";
        return 2;
    }

    (void)thin_c_abi_destroy_system_actor_handle(h);

    if (!pass) {
        std::cerr << failMsg << "\n";
        return 2;
    }
    return 0;
}
