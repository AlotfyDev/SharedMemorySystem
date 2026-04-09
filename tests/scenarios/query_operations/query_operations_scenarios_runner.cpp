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

// Query Operations Tests

ScenarioOutcome scenario_qo001_query_mapper_access_readiness() {
    // Tags: UT-MAP-004 (readiness projection contract)
    ScenarioOutcome out{};
    out.id = "QO-001";
    out.expected = "THIN_C_ABI_RESULT_OK with valid readiness view";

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

    thin_c_abi_access_readiness_view view{};
    r = thin_c_abi_query_mapper_access_readiness(h, mapper_id, &view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "query mapper access readiness before opening";

    // Cleanup
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo002_query_segmentor_status() {
    // Tags: UT-SEG-001 (segmentor status query)
    ScenarioOutcome out{};
    out.id = "QO-002";
    out.expected = "THIN_C_ABI_RESULT_OK with correct capacity and usage";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 512, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_status_view seg_view{};
    const auto r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg_view.capacity_bytes == 512 && seg_view.used_bytes == 0);
    out.notes = "query segmentor status (capacity=512, used=0)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo003_query_package_status() {
    // Tags: UT-PKG-001 (package status query)
    ScenarioOutcome out{};
    out.id = "QO-003";
    out.expected = "THIN_C_ABI_RESULT_OK with empty package status";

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

    thin_c_abi_package_status_view pkg_view{};
    const auto r = thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &pkg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && pkg_view.empty == 1U && pkg_view.membership_count == 0U);
    out.notes = "query package status (empty=true, membership=0)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo004_enumerate_package_segments_empty() {
    // Tags: UT-ABI-003 (enumeration on empty collection)
    ScenarioOutcome out{};
    out.id = "QO-004";
    out.expected = "THIN_C_ABI_RESULT_OK with count=0";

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

    uint64_t count = 999;
    const auto r = thin_c_abi_enumerate_package_segments_get_count(h, mapper_id, segmentor_id, package_id, &count);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && count == 0);
    out.notes = "enumerate empty package segments (count=0)";

    // Cleanup
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo005_enumerate_package_segments_with_data() {
    // Tags: UT-ABI-003 (enumeration with populated collection)
    ScenarioOutcome out{};
    out.id = "QO-005";
    out.expected = "THIN_C_ABI_RESULT_OK with count=3";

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

    // Create and attach 3 segments
    thin_c_abi_segment_id seg1 = 0, seg2 = 0, seg3 = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 32, &seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 32, &seg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg2 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 32, &seg3);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg3 failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach seg2 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg3);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach seg3 failed";
        destroy_handle_safe(h);
        return out;
    }

    uint64_t count = 0;
    r = thin_c_abi_enumerate_package_segments_get_count(h, mapper_id, segmentor_id, package_id, &count);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && count == 3);
    out.notes = "enumerate package segments with 3 attached segments";

    // Cleanup
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg1);
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg2);
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg3);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg1);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg2);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg3);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo006_query_segment_status() {
    // Tags: UT-SEG-002 (segment status query)
    ScenarioOutcome out{};
    out.id = "QO-006";
    out.expected = "THIN_C_ABI_RESULT_OK with correct segment size";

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
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 128, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_status_view seg_view{};
    r = thin_c_abi_query_segment(h, mapper_id, segmentor_id, seg, &seg_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && seg_view.size_bytes == 128);
    out.notes = "query segment status (size=128)";

    // Cleanup
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo007_query_mapper_backing_mode() {
    // Tags: UT-MAP-002 (mapper backing mode query)
    ScenarioOutcome out{};
    out.id = "QO-007";
    out.expected = "THIN_C_ABI_RESULT_OK with correct default backing mode";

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

    thin_c_abi_backing_mode mode = THIN_C_ABI_BACKING_MODE_ANONYMOUS;
    r = thin_c_abi_query_mapper_backing_mode(h, mapper_id, &mode);
    out.actual = code_name(r.code);
    // Default should be anonymous (0)
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && mode == THIN_C_ABI_BACKING_MODE_ANONYMOUS);
    out.notes = "query mapper backing mode (default=anonymous)";

    // Cleanup
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo008_query_segmentor_usage_after_allocation() {
    // Tags: UT-SEG-001 (segmentor usage tracking)
    ScenarioOutcome out{};
    out.id = "QO-008";
    out.expected = "THIN_C_ABI_RESULT_OK with increased usage after allocation";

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

    thin_c_abi_segmentor_status_view initial_view{};
    auto r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &initial_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "initial query_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    // Allocate a segment
    thin_c_abi_segment_id seg = 0;
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_status_view after_view{};
    r = thin_c_abi_query_segmentor(h, mapper_id, segmentor_id, &after_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK &&
               initial_view.capacity_bytes == 256 &&
               after_view.capacity_bytes == 256 &&
               after_view.used_bytes >= initial_view.used_bytes + 64);
    out.notes = "segmentor usage increases after allocation";

    // Cleanup
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_qo009_query_package_membership_after_attach() {
    // Tags: UT-PKG-001 (package membership tracking)
    ScenarioOutcome out{};
    out.id = "QO-009";
    out.expected = "THIN_C_ABI_RESULT_OK with membership_count=1 after attach";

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

    thin_c_abi_package_status_view initial_view{};
    auto r = thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &initial_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "initial query_package failed";
        destroy_handle_safe(h);
        return out;
    }

    // Allocate and attach a segment
    thin_c_abi_segment_id seg = 0;
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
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

    thin_c_abi_package_status_view after_view{};
    r = thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &after_view);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK &&
               initial_view.membership_count == 0 &&
               after_view.membership_count == 1 &&
               after_view.empty == 0);
    out.notes = "package membership increases after attach";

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

ScenarioOutcome scenario_qo010_enumerate_package_segments_detailed() {
    // Tags: UT-ABI-003 (detailed enumeration)
    ScenarioOutcome out{};
    out.id = "QO-010";
    out.expected = "THIN_C_ABI_RESULT_OK and enumerated segments match attached ones";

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

    // Create and attach 2 segments
    thin_c_abi_segment_id seg1 = 0, seg2 = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 32, &seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 32, &seg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg2 failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach seg2 failed";
        destroy_handle_safe(h);
        return out;
    }

    // Get count first
    uint64_t count = 0;
    r = thin_c_abi_enumerate_package_segments_get_count(h, mapper_id, segmentor_id, package_id, &count);
    if (r.code != THIN_C_ABI_RESULT_OK || count != 2) {
        out.actual = code_name(r.code);
        out.notes = "enumerate_package_segments_get_count failed or wrong count";
        destroy_handle_safe(h);
        return out;
    }

    // Enumerate the segments
    std::vector<thin_c_abi_segment_id> enumerated_segments(count);
    uint64_t actual_count = 0;
    r = thin_c_abi_enumerate_package_segments(h, mapper_id, segmentor_id, package_id,
                                           enumerated_segments.data(), count, &actual_count);

    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK && actual_count == 2 &&
               ((enumerated_segments[0] == seg1 && enumerated_segments[1] == seg2) ||
                (enumerated_segments[0] == seg2 && enumerated_segments[1] == seg1)));
    out.notes = "enumerate package segments returns attached segments";

    // Cleanup
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg1);
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg2);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg1);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg2);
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
    outcomes.push_back(scenario_qo001_query_mapper_access_readiness());
    outcomes.push_back(scenario_qo002_query_segmentor_status());
    outcomes.push_back(scenario_qo003_query_package_status());
    outcomes.push_back(scenario_qo004_enumerate_package_segments_empty());
    outcomes.push_back(scenario_qo005_enumerate_package_segments_with_data());
    outcomes.push_back(scenario_qo006_query_segment_status());
    outcomes.push_back(scenario_qo007_query_mapper_backing_mode());
    outcomes.push_back(scenario_qo008_query_segmentor_usage_after_allocation());
    outcomes.push_back(scenario_qo009_query_package_membership_after_attach());
    outcomes.push_back(scenario_qo010_enumerate_package_segments_detailed());

    write_results_csv(out_dir, outcomes, "QueryOperations_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "QueryOperations_Scenarios_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}