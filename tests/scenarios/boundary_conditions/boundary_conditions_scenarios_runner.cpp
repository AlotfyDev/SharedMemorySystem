#include "thin_c_abi.h"

#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <limits>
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

bool setup_basic_test(thin_c_abi_system_actor_handle h,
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
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 1024, &segmentor_id);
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

// Boundary Conditions Tests

ScenarioOutcome scenario_bc001_null_pointer_arguments() {
    // Tags: UT-ABI-002 (null pointer validation)
    ScenarioOutcome out{};
    out.id = "BC-001";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for all null pointer parameters";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    // Test create_mapper with null handle
    thin_c_abi_mapper_id tmp = 0;
    auto r = thin_c_abi_create_mapper(nullptr, &tmp);
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "create_mapper(null_handle) => " + code_name(r.code);
        out.notes = "expected invalid_argument";
        destroy_handle_safe(h);
        return out;
    }

    // Test create_mapper with null out parameter
    r = thin_c_abi_create_mapper(h, nullptr);
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "create_mapper(null_out) => " + code_name(r.code);
        out.notes = "expected invalid_argument";
        destroy_handle_safe(h);
        return out;
    }

    // Test query_segmentor with null view
    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    r = thin_c_abi_create_mapper(h, &mapper_id);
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
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, nullptr);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    out.notes = "null pointer arguments rejected";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc002_zero_size_segment_allocation() {
    // Tags: UT-SEG-002 (zero size segment)
    ScenarioOutcome out{};
    out.id = "BC-002";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for zero size segment";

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
    if (!setup_basic_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    const auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 0, &seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    out.notes = "zero size segment allocation rejected";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc003_maximum_size_segment_allocation() {
    // Tags: UT-SEG-002 (maximum size segment)
    ScenarioOutcome out{};
    out.id = "BC-003";
    out.expected = "THIN_C_ABI_RESULT_INSUFFICIENT_SPACE for oversized segment";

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
    if (!setup_basic_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    // Try to allocate more than capacity (1024 + 1)
    const auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 1025, &seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INSUFFICIENT_SPACE);
    out.notes = "oversized segment allocation rejected";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc004_invalid_id_operations() {
    // Tags: UT-ADM-002 (invalid ID handling)
    ScenarioOutcome out{};
    out.id = "BC-004";
    out.expected = "THIN_C_ABI_RESULT_NOT_FOUND for all invalid ID operations";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    // Test operations with invalid mapper ID
    thin_c_abi_segmentor_status_view seg_view{};
    auto r = thin_c_abi_query_segmentor(h, 99999, 1, &seg_view);
    if (r.code != THIN_C_ABI_RESULT_NOT_FOUND) {
        out.actual = "query_segmentor(invalid_mapper) => " + code_name(r.code);
        out.notes = "expected not_found";
        destroy_handle_safe(h);
        return out;
    }

    // Test operations with invalid segmentor ID
    thin_c_abi_mapper_id mapper_id = 0;
    r = thin_c_abi_create_mapper(h, &mapper_id);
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

    r = thin_c_abi_query_segmentor(h, mapper_id, 99999, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_NOT_FOUND);
    out.notes = "invalid ID operations rejected";

    // Cleanup
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc005_double_free_segment() {
    // Tags: UT-SEG-002 (double free protection)
    ScenarioOutcome out{};
    out.id = "BC-005";
    out.expected = "THIN_C_ABI_RESULT_NOT_FOUND on double free";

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
    if (!setup_basic_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    // First free should succeed
    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "first free_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    // Second free should fail
    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_NOT_FOUND);
    out.notes = "double free segment rejected";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc006_double_delete_mapper() {
    // Tags: UT-MAP-001 (double delete protection)
    ScenarioOutcome out{};
    out.id = "BC-006";
    out.expected = "THIN_C_ABI_RESULT_NOT_FOUND on double delete mapper";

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

    // First delete should succeed
    r = thin_c_abi_delete_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "first delete_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    // Second delete should fail
    r = thin_c_abi_delete_mapper(h, mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_NOT_FOUND);
    out.notes = "double delete mapper rejected";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc007_read_write_bounds_checking() {
    // Tags: UT-SEG-010/011 (bounds checking)
    ScenarioOutcome out{};
    out.id = "BC-007";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for out of bounds access";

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
    if (!setup_basic_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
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

    // Test reading beyond segment bounds
    uint8_t buffer[128];
    r = thin_c_abi_read_segment_data(h, mapper_id, segmentor_id, seg, 60, buffer, 10); // offset 60 + size 10 = 70 > 64
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "read_bounds_check => " + code_name(r.code);
        out.notes = "expected invalid_argument for bounds violation";
        destroy_handle_safe(h);
        return out;
    }

    // Test writing beyond segment bounds
    const uint8_t data[] = "test";
    r = thin_c_abi_write_segment_data(h, mapper_id, segmentor_id, seg, 62, data, 4); // offset 62 + size 4 = 66 > 64
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    out.notes = "read/write bounds checking enforced";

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

ScenarioOutcome scenario_bc008_negative_offset_access() {
    // Tags: UT-SEG-010/011 (negative offset handling)
    ScenarioOutcome out{};
    out.id = "BC-008";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for negative offset";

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
    if (!setup_basic_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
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

    // Test negative offset
    uint8_t buffer[10];
    r = thin_c_abi_read_segment_data(h, mapper_id, segmentor_id, seg, static_cast<thin_c_abi_size_value>(-1), buffer, 5);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    out.notes = "negative offset access rejected";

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

ScenarioOutcome scenario_bc009_maximum_id_values() {
    // Tags: UT-ADM-002 (maximum ID handling)
    ScenarioOutcome out{};
    out.id = "BC-009";
    out.expected = "THIN_C_ABI_RESULT_NOT_FOUND for maximum ID values";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    // Test with maximum possible ID values
    const thin_c_abi_mapper_id max_mapper_id = std::numeric_limits<thin_c_abi_mapper_id>::max();
    const thin_c_abi_segmentor_id max_segmentor_id = std::numeric_limits<thin_c_abi_segmentor_id>::max();
    const thin_c_abi_package_id max_package_id = std::numeric_limits<thin_c_abi_package_id>::max();

    thin_c_abi_segmentor_status_view seg_view{};
    auto r = thin_c_abi_query_segmentor(h, max_mapper_id, max_segmentor_id, &seg_view);
    if (r.code != THIN_C_ABI_RESULT_NOT_FOUND) {
        out.actual = "query_segmentor(max_ids) => " + code_name(r.code);
        out.notes = "expected not_found for max IDs";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_package_status_view pkg_view{};
    r = thin_c_abi_query_package(h, max_mapper_id, max_segmentor_id, max_package_id, &pkg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_NOT_FOUND);
    out.notes = "maximum ID values handled correctly";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_bc010_empty_data_operations() {
    // Tags: UT-SEG-010/011 (empty data operations)
    ScenarioOutcome out{};
    out.id = "BC-010";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for zero size read/write";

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
    if (!setup_basic_test(h, mapper_id, segmentor_id, package_id, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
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

    // Test zero size read
    uint8_t buffer[10];
    r = thin_c_abi_read_segment_data(h, mapper_id, segmentor_id, seg, 0, buffer, 0);
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "read_zero_size => " + code_name(r.code);
        out.notes = "expected invalid_argument for zero size";
        destroy_handle_safe(h);
        return out;
    }

    // Test zero size write
    const uint8_t data[] = "test";
    r = thin_c_abi_write_segment_data(h, mapper_id, segmentor_id, seg, 0, data, 0);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    out.notes = "zero size read/write operations rejected";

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

} // namespace

int main(int argc, char** argv) {
    std::string out_dir = ".";
    if (argc >= 2 && argv[1] != nullptr && argv[1][0] != '\0') {
        out_dir = argv[1];
    }

    std::vector<ScenarioOutcome> outcomes;
    outcomes.push_back(scenario_bc001_null_pointer_arguments());
    outcomes.push_back(scenario_bc002_zero_size_segment_allocation());
    outcomes.push_back(scenario_bc003_maximum_size_segment_allocation());
    outcomes.push_back(scenario_bc004_invalid_id_operations());
    outcomes.push_back(scenario_bc005_double_free_segment());
    outcomes.push_back(scenario_bc006_double_delete_mapper());
    outcomes.push_back(scenario_bc007_read_write_bounds_checking());
    outcomes.push_back(scenario_bc008_negative_offset_access());
    outcomes.push_back(scenario_bc009_maximum_id_values());
    outcomes.push_back(scenario_bc010_empty_data_operations());

    write_results_csv(out_dir, outcomes, "BoundaryConditions_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "BoundaryConditions_Scenarios_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}