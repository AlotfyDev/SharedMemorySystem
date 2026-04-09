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

struct LogProbe final {
    bool received{false};
    shm_log_record last{};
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

bool setup_mapper_segmentor_package(
    thin_c_abi_system_actor_handle h,
    thin_c_abi_mapper_id& mapper_id,
    thin_c_abi_segmentor_id& segmentor_id,
    thin_c_abi_package_id& package_id,
    const thin_c_abi_size_value segmentor_capacity,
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
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, segmentor_capacity, &segmentor_id);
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

// Core Functionality Tests - CRUD Operations

ScenarioOutcome scenario_cf001_create_mapper_basic() {
    // Tags: UT-MAP-001 (mapper creation)
    ScenarioOutcome out{};
    out.id = "CF-001";
    out.expected = "THIN_C_ABI_RESULT_OK";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    const auto r = thin_c_abi_create_mapper(h, &mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && mapper_id != 0);
    out.notes = "basic mapper creation";

    if (out.pass) {
        // Cleanup
        (void)thin_c_abi_delete_mapper(h, mapper_id);
    }
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf002_open_mapper_basic() {
    // Tags: UT-MAP-001 (mapper opening)
    ScenarioOutcome out{};
    out.id = "CF-002";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
        out.notes = "create_mapper failed before open";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic mapper opening";

    // Cleanup
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf003_create_segmentor_basic() {
    // Tags: UT-SEG-001 (segmentor creation)
    ScenarioOutcome out{};
    out.id = "CF-003";
    out.expected = "THIN_C_ABI_RESULT_OK";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    std::string err{};
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, /*package_id=*/0, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Segmentor was already created in setup, so this test validates creation worked
    thin_c_abi_segmentor_status_view seg_view{};
    const auto r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg_view.capacity_bytes == 256);
    out.notes = "basic segmentor creation with capacity 256";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf004_create_package_basic() {
    // Tags: UT-PKG-001 (package creation)
    ScenarioOutcome out{};
    out.id = "CF-004";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Package was already created in setup, so this test validates creation worked
    thin_c_abi_package_status_view pkg_view{};
    const auto r = thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &pkg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && pkg_view.empty == 1U && pkg_view.membership_count == 0U);
    out.notes = "basic package creation (empty initially)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf005_allocate_segment_basic() {
    // Tags: UT-SEG-002 (segment allocation)
    ScenarioOutcome out{};
    out.id = "CF-005";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    const auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg != 0);
    out.notes = "basic segment allocation (64 bytes)";

    if (out.pass) {
        // Cleanup
        (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    }
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf006_attach_segment_basic() {
    // Tags: UT-SEG-004 (segment attachment)
    ScenarioOutcome out{};
    out.id = "CF-006";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before attach";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic segment attachment to package";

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

ScenarioOutcome scenario_cf007_read_segment_data() {
    // Tags: UT-SEG-010 (segment data read)
    ScenarioOutcome out{};
    out.id = "CF-007";
    out.expected = "THIN_C_ABI_RESULT_OK and data matches written";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before read test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed before read test";
        destroy_handle_safe(h);
        return out;
    }

    // Write some test data
    const char test_data[] = "Hello, Shared Memory!";
    const size_t data_size = sizeof(test_data);
    r = thin_c_abi_write_segment_data(h, mapper_id, segmentor_id, seg, 0, reinterpret_cast<const uint8_t*>(test_data), data_size);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "write_segment_data failed";
        destroy_handle_safe(h);
        return out;
    }

    // Read back the data
    uint8_t read_buffer[64] = {};
    r = thin_c_abi_read_segment_data(h, mapper_id, segmentor_id, seg, 0, read_buffer, data_size);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && std::memcmp(read_buffer, test_data, data_size) == 0);
    out.notes = "segment data read matches written data";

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

ScenarioOutcome scenario_cf008_write_segment_data() {
    // Tags: UT-SEG-011 (segment data write)
    ScenarioOutcome out{};
    out.id = "CF-008";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before write test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed before write test";
        destroy_handle_safe(h);
        return out;
    }

    // Write some test data
    const char test_data[] = "Test data for write operation";
    const size_t data_size = sizeof(test_data);
    r = thin_c_abi_write_segment_data(h, mapper_id, segmentor_id, seg, 0, reinterpret_cast<const uint8_t*>(test_data), data_size);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic segment data write operation";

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

ScenarioOutcome scenario_cf009_detach_segment_basic() {
    // Tags: UT-SEG-004 (segment detachment)
    ScenarioOutcome out{};
    out.id = "CF-009";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before detach";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed before detach";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic segment detachment from package";

    // Cleanup
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf010_free_segment_basic() {
    // Tags: UT-SEG-002 (segment deallocation)
    ScenarioOutcome out{};
    out.id = "CF-010";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before free";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic segment deallocation";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf011_delete_package_basic() {
    // Tags: UT-PKG-001 (package deletion)
    ScenarioOutcome out{};
    out.id = "CF-011";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 256, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    const auto r = thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic package deletion";

    // Cleanup
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf012_delete_segmentor_basic() {
    // Tags: UT-SEG-001 (segmentor deletion)
    ScenarioOutcome out{};
    out.id = "CF-012";
    out.expected = "THIN_C_ABI_RESULT_OK";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    std::string err{};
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
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic segmentor deletion";

    // Cleanup
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf013_close_mapper_basic() {
    // Tags: UT-MAP-001 (mapper closing)
    ScenarioOutcome out{};
    out.id = "CF-013";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
        out.notes = "create_mapper failed before close";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed before close";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_close_mapper(h, mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic mapper closing";

    // Cleanup
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_cf014_delete_mapper_basic() {
    // Tags: UT-MAP-001 (mapper deletion)
    ScenarioOutcome out{};
    out.id = "CF-014";
    out.expected = "THIN_C_ABI_RESULT_OK";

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
        out.notes = "create_mapper failed before delete";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_mapper(h, mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "basic mapper deletion";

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
    outcomes.push_back(scenario_cf001_create_mapper_basic());
    outcomes.push_back(scenario_cf002_open_mapper_basic());
    outcomes.push_back(scenario_cf003_create_segmentor_basic());
    outcomes.push_back(scenario_cf004_create_package_basic());
    outcomes.push_back(scenario_cf005_allocate_segment_basic());
    outcomes.push_back(scenario_cf006_attach_segment_basic());
    outcomes.push_back(scenario_cf007_read_segment_data());
    outcomes.push_back(scenario_cf008_write_segment_data());
    outcomes.push_back(scenario_cf009_detach_segment_basic());
    outcomes.push_back(scenario_cf010_free_segment_basic());
    outcomes.push_back(scenario_cf011_delete_package_basic());
    outcomes.push_back(scenario_cf012_delete_segmentor_basic());
    outcomes.push_back(scenario_cf013_close_mapper_basic());
    outcomes.push_back(scenario_cf014_delete_mapper_basic());

    write_results_csv(out_dir, outcomes, "CoreFunctionality_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "CoreFunctionality_Scenarios_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}