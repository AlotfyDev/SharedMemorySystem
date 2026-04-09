#include "thin_c_abi.h"

#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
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

bool setup_mapper_with_backing(thin_c_abi_system_actor_handle h, thin_c_abi_mapper_id& mapper_id, thin_c_abi_backing_mode backing_mode, std::string& err) {
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "create_mapper failed: " + code_name(r.code);
        return false;
    }

    r = thin_c_abi_configure_mapper_backing_mode(h, mapper_id, backing_mode);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "configure_mapper_backing_mode failed: " + code_name(r.code);
        return false;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        err = "open_mapper failed: " + code_name(r.code);
        return false;
    }

    return true;
}

// Configuration Variations Tests

ScenarioOutcome scenario_cv001_anonymous_backing_mode() {
    // Tags: UT-MAP-002 (anonymous backing configuration)
    ScenarioOutcome out{};
    out.id = "CV-001";
    out.expected = "THIN_C_ABI_RESULT_OK with anonymous backing mode";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    std::string err{};
    if (!setup_mapper_with_backing(h, mapper_id, THIN_C_ABI_BACKING_MODE_ANONYMOUS, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_backing_mode mode = THIN_C_ABI_BACKING_MODE_FILE_BACKED; // Different from what we set
    auto r = thin_c_abi_query_mapper_backing_mode(h, mapper_id, &mode);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && mode == THIN_C_ABI_BACKING_MODE_ANONYMOUS);
    out.notes = "anonymous backing mode configuration and query";

    // Cleanup
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv002_file_backed_backing_mode() {
    // Tags: UT-MAP-002 (file-backed backing configuration)
    ScenarioOutcome out{};
    out.id = "CV-002";
    out.expected = "THIN_C_ABI_RESULT_OK with file-backed backing mode";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    std::string err{};
    if (!setup_mapper_with_backing(h, mapper_id, THIN_C_ABI_BACKING_MODE_FILE_BACKED, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_backing_mode mode = THIN_C_ABI_BACKING_MODE_ANONYMOUS; // Different from what we set
    auto r = thin_c_abi_query_mapper_backing_mode(h, mapper_id, &mode);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && mode == THIN_C_ABI_BACKING_MODE_FILE_BACKED);
    out.notes = "file-backed backing mode configuration and query";

    // Cleanup
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv003_small_segmentor_capacity() {
    // Tags: UT-SEG-001 (small capacity configuration)
    ScenarioOutcome out{};
    out.id = "CV-003";
    out.expected = "THIN_C_ABI_RESULT_OK with small capacity (64 bytes)";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 64, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_status_view seg_view{};
    r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg_view.capacity_bytes == 64);
    out.notes = "small segmentor capacity (64 bytes)";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv004_large_segmentor_capacity() {
    // Tags: UT-SEG-001 (large capacity configuration)
    ScenarioOutcome out{};
    out.id = "CV-004";
    out.expected = "THIN_C_ABI_RESULT_OK with large capacity (1MB)";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    const thin_c_abi_size_value large_capacity = 1024 * 1024; // 1MB
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, large_capacity, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_status_view seg_view{};
    r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg_view.capacity_bytes == large_capacity);
    out.notes = "large segmentor capacity (1MB)";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv005_multiple_segmentors_same_mapper() {
    // Tags: UT-SEG-001 (multiple segmentors per mapper)
    ScenarioOutcome out{};
    out.id = "CV-005";
    out.expected = "THIN_C_ABI_RESULT_OK with multiple segmentors";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id seg1_id = 0, seg2_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &seg1_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create first segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 512, &seg2_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create second segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    // Verify both exist and have different IDs
    thin_c_abi_segmentor_status_view seg1_view{}, seg2_view{};
    r = thin_c_abi_query_segmentor(h, mapper_id, seg1_id, &seg1_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query first segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_query_segmentor(h, mapper_id, seg2_id, &seg2_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK &&
               seg1_view.capacity_bytes == 256 &&
               seg2_view.capacity_bytes == 512 &&
               seg1_id != seg2_id);
    out.notes = "multiple segmentors with different capacities";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, seg1_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, seg2_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv006_multiple_packages_same_segmentor() {
    // Tags: UT-PKG-001 (multiple packages per segmentor)
    ScenarioOutcome out{};
    out.id = "CV-006";
    out.expected = "THIN_C_ABI_RESULT_OK with multiple packages";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id pkg1_id = 0, pkg2_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 512, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &pkg1_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create first package failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &pkg2_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create second package failed";
        destroy_handle_safe(h);
        return out;
    }

    // Verify both exist and have different IDs
    thin_c_abi_package_status_view pkg1_view{}, pkg2_view{};
    r = thin_c_abi_query_package(h, mapper_id, segmentor_id, pkg1_id, &pkg1_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query first package failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_query_package(h, mapper_id, segmentor_id, pkg2_id, &pkg2_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK &&
               pkg1_view.empty == 1U &&
               pkg2_view.empty == 1U &&
               pkg1_id != pkg2_id);
    out.notes = "multiple packages per segmentor";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, pkg1_id);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, pkg2_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv007_various_segment_sizes() {
    // Tags: UT-SEG-002 (various segment sizes)
    ScenarioOutcome out{};
    out.id = "CV-007";
    out.expected = "THIN_C_ABI_RESULT_OK with various segment sizes";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 1024, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &package_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_package failed";
        destroy_handle_safe(h);
        return out;
    }

    // Test various segment sizes: 1, 16, 64, 256 bytes
    std::vector<thin_c_abi_size_value> sizes = {1, 16, 64, 256};
    std::vector<thin_c_abi_segment_id> segments;

    bool all_allocated = true;
    for (auto size : sizes) {
        thin_c_abi_segment_id seg = 0;
        r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, size, &seg);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            all_allocated = false;
            break;
        }
        segments.push_back(seg);
    }

    if (!all_allocated) {
        out.actual = code_name(r.code);
        out.notes = "failed to allocate segments of various sizes";
        destroy_handle_safe(h);
        return out;
    }

    // Verify sizes
    bool sizes_correct = true;
    for (size_t i = 0; i < segments.size(); ++i) {
        thin_c_abi_segment_status_view seg_view{};
        r = thin_c_abi_query_segment(h, mapper_id, segmentor_id, segments[i], &seg_view);
        if (r.code != THIN_C_ABI_RESULT_OK || seg_view.size_bytes != sizes[i]) {
            sizes_correct = false;
            break;
        }
    }

    out.actual = sizes_correct ? "THIN_C_ABI_RESULT_OK" : "size_mismatch";
    out.pass = all_allocated && sizes_correct;
    out.notes = "various segment sizes (1, 16, 64, 256 bytes)";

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

ScenarioOutcome scenario_cv008_zero_capacity_segmentor() {
    // Tags: UT-SEG-001 (zero capacity edge case)
    ScenarioOutcome out{};
    out.id = "CV-008";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for zero capacity";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 0, &segmentor_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    out.notes = "zero capacity segmentor rejected";

    // Cleanup
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv009_maximum_reasonable_capacity() {
    // Tags: UT-SEG-001 (maximum capacity configuration)
    ScenarioOutcome out{};
    out.id = "CV-009";
    out.expected = "THIN_C_ABI_RESULT_OK with large capacity (10MB)";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    const thin_c_abi_size_value max_capacity = 10 * 1024 * 1024; // 10MB
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, max_capacity, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_status_view seg_view{};
    r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg_view.capacity_bytes == max_capacity);
    out.notes = "maximum reasonable capacity (10MB)";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cv010_backing_mode_change_after_open_fails() {
    // Tags: UT-MAP-002 (backing mode immutability after open)
    ScenarioOutcome out{};
    out.id = "CV-010";
    out.expected = "THIN_C_ABI_RESULT_INVALID_STATE when changing backing mode after open";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    // Try to change backing mode after open - should fail
    r = thin_c_abi_configure_mapper_backing_mode(h, mapper_id, THIN_C_ABI_BACKING_MODE_FILE_BACKED);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_STATE);
    out.notes = "backing mode change after open rejected";

    // Cleanup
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
    outcomes.push_back(scenario_cv001_anonymous_backing_mode());
    outcomes.push_back(scenario_cv002_file_backed_backing_mode());
    outcomes.push_back(scenario_cv003_small_segmentor_capacity());
    outcomes.push_back(scenario_cv004_large_segmentor_capacity());
    outcomes.push_back(scenario_cv005_multiple_segmentors_same_mapper());
    outcomes.push_back(scenario_cv006_multiple_packages_same_segmentor());
    outcomes.push_back(scenario_cv007_various_segment_sizes());
    outcomes.push_back(scenario_cv008_zero_capacity_segmentor());
    outcomes.push_back(scenario_cv009_maximum_reasonable_capacity());
    outcomes.push_back(scenario_cv010_backing_mode_change_after_open_fails());

    write_results_csv(out_dir, outcomes, "ConfigurationVariations_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "ConfigurationVariations_Scenarios_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}