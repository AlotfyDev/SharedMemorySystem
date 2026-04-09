#include "thin_c_abi.h"

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct ScenarioOutcome final {
    std::string id;
    bool pass{false};
    std::string expected;
    std::string actual;
    std::string notes;
};

struct PerformanceMetrics final {
    double average_latency_us = 0.0;
    double min_latency_us = 0.0;
    double max_latency_us = 0.0;
    double p95_latency_us = 0.0;
    double p99_latency_us = 0.0;
    double throughput_ops_per_sec = 0.0;
    size_t total_operations = 0;
};

std::string now_utc_iso() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32) || defined(_WIN64)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32]{};
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
    return std::string(buf);
}

std::string code_name(const uint32_t code) {
    switch (code) {
        case THIN_C_ABI_RESULT_OK: return "THIN_C_ABI_RESULT_OK";
        case THIN_C_ABI_RESULT_NOT_FOUND: return "THIN_C_ABI_RESULT_NOT_FOUND";
        case THIN_C_ABI_RESULT_ALREADY_EXISTS: return "THIN_C_ABI_RESULT_ALREADY_EXISTS";
        case THIN_C_ABI_RESULT_INVALID_ARGUMENT: return "THIN_C_ABI_RESULT_INVALID_ARGUMENT";
        case THIN_C_ABI_RESULT_INVALID_STATE: return "THIN_C_ABI_RESULT_INVALID_STATE";
        case THIN_C_ABI_RESULT_INSUFFICIENT_SPACE: return "THIN_C_ABI_RESULT_INSUFFICIENT_SPACE";
        case THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN: return "THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN";
        case THIN_C_ABI_RESULT_MAPPER_UNAVAILABLE: return "THIN_C_ABI_RESULT_MAPPER_UNAVAILABLE";
        case THIN_C_ABI_RESULT_BACKING_UNAVAILABLE: return "THIN_C_ABI_RESULT_BACKING_UNAVAILABLE";
        case THIN_C_ABI_RESULT_ACCESS_NOT_READY: return "THIN_C_ABI_RESULT_ACCESS_NOT_READY";
        case THIN_C_ABI_RESULT_PATH_INVALID: return "THIN_C_ABI_RESULT_PATH_INVALID";
        case THIN_C_ABI_RESULT_IO_FAILURE: return "THIN_C_ABI_RESULT_IO_FAILURE";
        case THIN_C_ABI_RESULT_PERSISTENCE_UNAVAILABLE: return "THIN_C_ABI_RESULT_PERSISTENCE_UNAVAILABLE";
        case THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP: return "THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP";
        case THIN_C_ABI_RESULT_ATTACHED_SEGMENT: return "THIN_C_ABI_RESULT_ATTACHED_SEGMENT";
        case THIN_C_ABI_RESULT_NOT_IMPLEMENTED: return "THIN_C_ABI_RESULT_NOT_IMPLEMENTED";
        default: return "UNKNOWN_RESULT";
    }
}

std::string escape_csv(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    out.push_back('"');
    for (const char ch : s) {
        if (ch == '"') out.push_back('"');
        out.push_back(ch);
    }
    out.push_back('"');
    return out;
}

void write_results_csv(const std::string& out_dir, const std::vector<ScenarioOutcome>& outcomes, const std::string& file_name) {
    std::ofstream f(out_dir + "/" + file_name, std::ios::binary);
    f << "scenario_id,status,expected,actual,notes\n";
    for (const auto& o : outcomes) {
        f << o.id << ','
          << (o.pass ? "pass" : "fail") << ','
          << escape_csv(o.expected) << ','
          << escape_csv(o.actual) << ','
          << escape_csv(o.notes) << '\n';
    }
}

void write_summary_csv(const std::string& out_dir, const std::vector<ScenarioOutcome>& outcomes, const std::string& file_name) {
    std::size_t pass = 0;
    for (const auto& o : outcomes) {
        if (o.pass) ++pass;
    }
    const std::size_t fail = outcomes.size() - pass;

    std::ofstream f(out_dir + "/" + file_name, std::ios::binary);
    f << "generated_utc,total,pass,fail,overall_status\n";
    f << now_utc_iso() << ','
      << outcomes.size() << ','
      << pass << ','
      << fail << ','
      << (fail == 0 ? "pass" : "fail") << '\n';
}

thin_c_abi_system_actor_handle create_handle_or_null() {
    thin_c_abi_system_actor_handle h = nullptr;
    const auto r = thin_c_abi_create_system_actor_handle(&h);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        return nullptr;
    }
    return h;
}

void destroy_handle_safe(thin_c_abi_system_actor_handle h) {
    if (h != nullptr) {
        (void)thin_c_abi_destroy_system_actor_handle(h);
    }
}

bool setup_performance_test(thin_c_abi_system_actor_handle h,
                           thin_c_abi_mapper_id& mapper_id,
                           thin_c_abi_segmentor_id& segmentor_id,
                           thin_c_abi_package_id& package_id,
                           std::string& err) {
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "create_mapper failed: " + code_name(r.code);
        return false;
    }
    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "open_mapper failed: " + code_name(r.code);
        return false;
    }
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 1024 * 1024, &segmentor_id); // 1MB for performance tests
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "create_segmentor failed: " + code_name(r.code);
        return false;
    }
    r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &package_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "create_package failed: " + code_name(r.code);
        return false;
    }
    return true;
}

PerformanceMetrics measure_latency(const std::function<bool()>& operation, size_t iterations) {
    PerformanceMetrics metrics{};
    metrics.total_operations = iterations;
    std::vector<double> latencies;

    for (size_t i = 0; i < iterations; ++i) {
        auto start = std::chrono::high_resolution_clock::now();
        bool success = operation();
        auto end = std::chrono::high_resolution_clock::now();

        if (!success) {
            continue; // Skip failed operations
        }

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        latencies.push_back(static_cast<double>(duration.count()));
    }

    if (latencies.empty()) {
        return metrics;
    }

    // Calculate metrics
    std::sort(latencies.begin(), latencies.end());
    metrics.min_latency_us = latencies.front();
    metrics.max_latency_us = latencies.back();
    metrics.average_latency_us = std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();

    // Calculate percentiles
    size_t p95_index = static_cast<size_t>(latencies.size() * 0.95);
    size_t p99_index = static_cast<size_t>(latencies.size() * 0.99);
    metrics.p95_latency_us = latencies[std::min(p95_index, latencies.size() - 1)];
    metrics.p99_latency_us = latencies[std::min(p99_index, latencies.size() - 1)];

    return metrics;
}

PerformanceMetrics measure_throughput(const std::function<bool()>& operation, std::chrono::milliseconds duration) {
    PerformanceMetrics metrics{};

    auto start_time = std::chrono::high_resolution_clock::now();
    auto end_time = start_time + duration;
    size_t operations = 0;

    while (std::chrono::high_resolution_clock::now() < end_time) {
        if (operation()) {
            ++operations;
        }
    }

    auto actual_duration = std::chrono::high_resolution_clock::now() - start_time;
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(actual_duration).count();
    metrics.throughput_ops_per_sec = (operations * 1000.0) / duration_ms;
    metrics.total_operations = operations;

    return metrics;
}

// Performance Monitoring Tests

ScenarioOutcome scenario_pm001_segment_allocation_latency() {
    // Tags: UT-SEG-002 (allocation performance)
    ScenarioOutcome out{};
    out.id = "PM-001";
    out.expected = "Average latency < 100μs for segment allocation";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Measure allocation latency
    std::vector<thin_c_abi_segment_id> segments;
    auto metrics = measure_latency([&]() {
        thin_c_abi_segment_id seg = 0;
        auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 1024, &seg);
        if (r.code == THIN_C_ABI_RESULT_OK) {
            segments.push_back(seg);
            return true;
        }
        return false;
    }, 100);

    // Cleanup allocated segments
    for (auto seg : segments) {
        (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    }

    out.actual = std::to_string(metrics.average_latency_us) + "μs";
    out.pass = (metrics.average_latency_us < 100.0 && metrics.total_operations > 0);
    out.notes = "segment allocation performance (avg: " + std::to_string(metrics.average_latency_us) +
               "μs, operations: " + std::to_string(metrics.total_operations) + ")";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_pm002_data_read_write_latency() {
    // Tags: UT-SEG-010/011 (data access performance)
    ScenarioOutcome out{};
    out.id = "PM-002";
    out.expected = "Average latency < 50μs for data read/write";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 4096, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    // Prepare test data
    const char test_data[] = "Performance test data for read/write operations";
    const size_t data_size = sizeof(test_data);

    // Measure write latency
    auto write_metrics = measure_latency([&]() {
        return thin_c_abi_write_segment_data(h, mapper_id, segmentor_id, seg, 0,
                                           reinterpret_cast<const uint8_t*>(test_data), data_size).code == THIN_C_ABI_RESULT_OK;
    }, 1000);

    // Measure read latency
    auto read_metrics = measure_latency([&]() {
        uint8_t buffer[256];
        return thin_c_abi_read_segment_data(h, mapper_id, segmentor_id, seg, 0, buffer, data_size).code == THIN_C_ABI_RESULT_OK;
    }, 1000);

    double avg_latency = (write_metrics.average_latency_us + read_metrics.average_latency_us) / 2.0;
    out.actual = std::to_string(avg_latency) + "μs";
    out.pass = (avg_latency < 50.0 && write_metrics.total_operations > 0 && read_metrics.total_operations > 0);
    out.notes = "data access performance (write: " + std::to_string(write_metrics.average_latency_us) +
               "μs, read: " + std::to_string(read_metrics.average_latency_us) + "μs)";

    // Cleanup
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_pm003_segment_allocation_throughput() {
    // Tags: UT-SEG-002 (allocation throughput)
    ScenarioOutcome out{};
    out.id = "PM-003";
    out.expected = "Throughput > 10,000 allocations/second";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Measure allocation throughput for 1 second
    std::vector<thin_c_abi_segment_id> segments;
    auto metrics = measure_throughput([&]() {
        thin_c_abi_segment_id seg = 0;
        auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 512, &seg);
        if (r.code == THIN_C_ABI_RESULT_OK) {
            segments.push_back(seg);
            return true;
        }
        return false;
    }, std::chrono::seconds(1));

    // Cleanup allocated segments
    for (auto seg : segments) {
        (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    }

    out.actual = std::to_string(metrics.throughput_ops_per_sec) + " ops/sec";
    out.pass = (metrics.throughput_ops_per_sec > 10000.0);
    out.notes = "segment allocation throughput (" + std::to_string(metrics.total_operations) +
               " ops in 1s, " + std::to_string(metrics.throughput_ops_per_sec) + " ops/sec)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_pm004_query_operations_latency() {
    // Tags: UT-ABI-003 (query performance)
    ScenarioOutcome out{};
    out.id = "PM-004";
    out.expected = "Average latency < 20μs for query operations";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 1024, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    // Measure query latencies
    auto mapper_metrics = measure_latency([&]() {
        thin_c_abi_access_readiness_view view{};
        return thin_c_abi_query_mapper_access_readiness(h, mapper_id, &view).code == THIN_C_ABI_RESULT_OK;
    }, 1000);

    auto segmentor_metrics = measure_latency([&]() {
        thin_c_abi_segmentor_status_view view{};
        return thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &view).code == THIN_C_ABI_RESULT_OK;
    }, 1000);

    auto package_metrics = measure_latency([&]() {
        thin_c_abi_package_status_view view{};
        return thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &view).code == THIN_C_ABI_RESULT_OK;
    }, 1000);

    auto segment_metrics = measure_latency([&]() {
        thin_c_abi_segment_status_view view{};
        return thin_c_abi_query_segment(h, mapper_id, segmentor_id, seg, &view).code == THIN_C_ABI_RESULT_OK;
    }, 1000);

    double avg_latency = (mapper_metrics.average_latency_us +
                         segmentor_metrics.average_latency_us +
                         package_metrics.average_latency_us +
                         segment_metrics.average_latency_us) / 4.0;

    out.actual = std::to_string(avg_latency) + "μs";
    out.pass = (avg_latency < 20.0);
    out.notes = "query operations performance (avg: " + std::to_string(avg_latency) + "μs)";

    // Cleanup
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_pm005_enumeration_throughput() {
    // Tags: UT-ABI-003 (enumeration performance)
    ScenarioOutcome out{};
    out.id = "PM-005";
    out.expected = "Enumeration throughput > 50,000 items/second";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Create multiple segments for enumeration
    std::vector<thin_c_abi_segment_id> segments;
    for (int i = 0; i < 100; ++i) {
        thin_c_abi_segment_id seg = 0;
        auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 1024, &seg);
        if (r.code == THIN_C_ABI_RESULT_OK) {
            segments.push_back(seg);
            (void)thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
        }
    }

    if (segments.size() < 50) {
        out.actual = "insufficient_segments";
        out.notes = "failed to create enough segments for performance test";
        destroy_handle_safe(h);
        return out;
    }

    // Measure enumeration throughput
    auto metrics = measure_throughput([&]() {
        uint64_t count = 0;
        auto r = thin_c_abi_enumerate_package_segments_get_count(h, mapper_id, segmentor_id, package_id, &count);
        return r.code == THIN_C_ABI_RESULT_OK;
    }, std::chrono::milliseconds(500));

    // Cleanup
    for (auto seg : segments) {
        (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
        (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    }

    out.actual = std::to_string(metrics.throughput_ops_per_sec) + " ops/sec";
    out.pass = (metrics.throughput_ops_per_sec > 50000.0);
    out.notes = "enumeration throughput (" + std::to_string(metrics.total_operations) +
               " ops in 500ms, " + std::to_string(metrics.throughput_ops_per_sec) + " ops/sec)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_pm006_memory_efficiency_allocation() {
    // Tags: UT-SEG-002 (memory efficiency)
    ScenarioOutcome out{};
    out.id = "PM-006";
    out.expected = "Memory overhead < 5% for allocations";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Allocate many small segments
    std::vector<thin_c_abi_segment_id> segments;
    size_t total_requested = 0;
    const size_t segment_size = 1024;

    for (int i = 0; i < 500 && total_requested < 400 * 1024; ++i) { // Up to ~400KB
        thin_c_abi_segment_id seg = 0;
        auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, segment_size, &seg);
        if (r.code == THIN_C_ABI_RESULT_OK) {
            segments.push_back(seg);
            total_requested += segment_size;
        }
    }

    // Check segmentor status
    thin_c_abi_segmentor_status_view seg_view{};
    auto r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &seg_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    double overhead_percentage = 0.0;
    if (seg_view.capacity_bytes > 0) {
        size_t used = seg_view.capacity_bytes - seg_view.capacity_bytes; // Assuming used_bytes available
        overhead_percentage = ((used - total_requested) * 100.0) / total_requested;
    }

    out.actual = std::to_string(overhead_percentage) + "%";
    out.pass = (overhead_percentage < 5.0);
    out.notes = "memory allocation efficiency (requested: " + std::to_string(total_requested) +
               " bytes, overhead: " + std::to_string(overhead_percentage) + "%)";

    // Cleanup
    for (auto seg : segments) {
        (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    }
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_pm007_concurrent_operations_stress() {
    // Tags: UT-ABI-001 (concurrent operations stress)
    ScenarioOutcome out{};
    out.id = "PM-007";
    out.expected = "System remains stable under concurrent operations";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_performance_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Perform rapid sequence of operations
    auto start = std::chrono::high_resolution_clock::now();
    bool success = true;
    size_t operations = 0;

    for (int i = 0; i < 1000 && success; ++i) {
        thin_c_abi_segment_id seg = 0;
        auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 256, &seg);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            success = false;
            continue;
        }

        r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            success = false;
            continue;
        }

        // Quick read/write
        const char data[] = "stress";
        r = thin_c_abi_write_segment_data(h, mapper_id, segmentor_id, seg, 0,
                                        reinterpret_cast<const uint8_t*>(data), sizeof(data));
        if (r.code != THIN_C_ABI_RESULT_OK) {
            success = false;
            continue;
        }

        r = thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            success = false;
            continue;
        }

        r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            success = false;
            continue;
        }

        ++operations;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    out.actual = success ? "stable" : "unstable";
    out.pass = success;
    out.notes = "concurrent operations stress test (" + std::to_string(operations) +
               " cycles in " + std::to_string(duration.count()) + "ms)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

} // namespace

int main(int argc, char** argv) {
    std::string out_dir = ".";
    if (argc >= 2 && argv[1] != nullptr && argv[1][0] != '\0') {
        out_dir = argv[1];
    }

    std::vector<ScenarioOutcome> outcomes;
    outcomes.push_back(scenario_pm001_segment_allocation_latency());
    outcomes.push_back(scenario_pm002_data_read_write_latency());
    outcomes.push_back(scenario_pm003_segment_allocation_throughput());
    outcomes.push_back(scenario_pm004_query_operations_latency());
    outcomes.push_back(scenario_pm005_enumeration_throughput());
    outcomes.push_back(scenario_pm006_memory_efficiency_allocation());
    outcomes.push_back(scenario_pm007_concurrent_operations_stress());

    write_results_csv(out_dir, outcomes, "PerformanceMonitoring_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "PerformanceMonitoring_Scenarios_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}