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

ScenarioOutcome scenario_s001_insufficient_space() {
    // Tags: UT-SEG-003 (capacity enforcement)
    ScenarioOutcome out{};
    out.id = "S-001";
    out.expected = "THIN_C_ABI_RESULT_INSUFFICIENT_SPACE";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 64, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    const auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 65, &seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INSUFFICIENT_SPACE);
    out.notes = "allocate size=65 on capacity=64";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s002_duplicate_membership() {
    // Tags: UT-PKG-001 (no duplicates), UT-SEG-007 (duplicate membership guard)
    ScenarioOutcome out{};
    out.id = "S-002";
    out.expected = "THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before duplicate test";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "first attach failed unexpectedly";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP);
    out.notes = "second attach on same segment/package";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s003_detach_absent() {
    // Tags: UT-PKG-002 (absent detach -> not_found)
    ScenarioOutcome out{};
    out.id = "S-003";
    out.expected = "THIN_C_ABI_RESULT_NOT_FOUND";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before detach_absent test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_NOT_FOUND);
    out.notes = "detach without prior attach";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s004_valid_file_backed_readiness() {
    // Tags: UT-MAP-004 (readiness projection contract)
    ScenarioOutcome out{};
    out.id = "S-004";
    out.expected = "open: mapper_available=1,backing_ready=1; close: mapper_available=0,backing_ready=0";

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

    r = thin_c_abi_configure_mapper_backing_mode(h, mapper_id, THIN_C_ABI_BACKING_MODE_FILE_BACKED);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "configure_mapper_backing_mode failed";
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

    thin_c_abi_access_readiness_view open_view{};
    r = thin_c_abi_query_mapper_access_readiness(h, mapper_id, &open_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query open readiness failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_close_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "close_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_access_readiness_view closed_view{};
    r = thin_c_abi_query_mapper_access_readiness(h, mapper_id, &closed_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query closed readiness failed";
        destroy_handle_safe(h);
        return out;
    }

    const bool open_ok = (open_view.mapper_available == 1U && open_view.backing_ready == 1U);
    const bool closed_ok = (closed_view.mapper_available == 0U && closed_view.backing_ready == 0U);
    out.pass = open_ok && closed_ok;

    std::ostringstream oss;
    oss << "open(mapper_available=" << open_view.mapper_available
        << ",backing_ready=" << open_view.backing_ready << "); "
        << "close(mapper_available=" << closed_view.mapper_available
        << ",backing_ready=" << closed_view.backing_ready << ")";
    out.actual = oss.str();
    out.notes = "file-backed readiness projection";

    destroy_handle_safe(h);
    return out;
}

void THIN_C_ABI_CALL info_sink_capture(const shm_log_record* record, void* user_data) {
    if (record == nullptr || user_data == nullptr) return;
    auto* probe = static_cast<LogProbe*>(user_data);
    probe->received = true;
    probe->last = *record;
}

ScenarioOutcome scenario_s005_logging_callback_delivery() {
    // Tags: UT-ABI-004 (logging callback delivery + field preservation)
    ScenarioOutcome out{};
    out.id = "S-005";
    out.expected = "log callback receives preserved category,event_code,message,ids and value0..value3";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    LogProbe probe{};
    auto r = thin_c_abi_register_info_logger(h, &info_sink_capture, &probe);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "register_info_logger failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id package_id = 0;
    std::string err{};
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before logging verify";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed before logging verify";
        destroy_handle_safe(h);
        return out;
    }

    const bool pass = probe.received
        && probe.last.category == SHM_LOG_CATEGORY_MEMBERSHIP
        && probe.last.event_code == SHM_LOG_EVENT_SEGMENT_ATTACH_SUCCEEDED
        && probe.last.mapper_id == mapper_id
        && probe.last.segmentor_id == segmentor_id
        && probe.last.package_id == package_id
        && probe.last.segment_id == seg
        && probe.last.value0 == 0
        && probe.last.value1 == 0
        && probe.last.value2 == 0
        && probe.last.value3 == 0
        && probe.last.message[0] != '\0';

    out.pass = pass;
    std::ostringstream oss;
    oss << "received=" << (probe.received ? 1 : 0)
        << ",category=" << probe.last.category
        << ",event_code=" << probe.last.event_code
        << ",mapper_id=" << probe.last.mapper_id
        << ",segmentor_id=" << probe.last.segmentor_id
        << ",package_id=" << probe.last.package_id
        << ",segment_id=" << probe.last.segment_id
        << ",v0=" << probe.last.value0
        << ",v1=" << probe.last.value1
        << ",v2=" << probe.last.value2
        << ",v3=" << probe.last.value3;
    out.actual = oss.str();
    out.notes = "callback capture based on segment attach success event";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_h001_happy_path_end_to_end() {
    // Tags: UT-ABI-003 (view consistency), UT-MAP-006 (deletion readiness gating via cleanup path)
    ScenarioOutcome out{};
    out.id = "H-001";
    out.expected = "All happy-path operations succeed and observable views are consistent";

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

    // Allocate + attach two segments.
    thin_c_abi_segment_id seg1 = 0;
    thin_c_abi_segment_id seg2 = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 16, &seg2);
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

    // Query: package membership_count should be 2.
    thin_c_abi_package_status_view pkg_view{};
    r = thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &pkg_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query_package failed";
        destroy_handle_safe(h);
        return out;
    }

    // Enumeration: package segments count should match.
    uint64_t enum_count = 0;
    r = thin_c_abi_enumerate_package_segments_get_count(h, mapper_id, segmentor_id, package_id, &enum_count);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "enumerate_package_segments_get_count failed";
        destroy_handle_safe(h);
        return out;
    }

    const bool views_ok = (pkg_view.empty == 0U && pkg_view.membership_count == 2U && enum_count == 2U);
    if (!views_ok) {
        std::ostringstream oss;
        oss << "pkg.empty=" << pkg_view.empty << ",pkg.membership_count=" << pkg_view.membership_count << ",enum_count=" << enum_count;
        out.actual = oss.str();
        out.notes = "view/enumeration mismatch on happy path";
        destroy_handle_safe(h);
        return out;
    }

    // Cleanup happy path: detach -> free -> delete package/segmentor -> close/delete mapper.
    r = thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "detach seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "detach seg2 failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "free seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "free seg2 failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "delete_package failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "delete_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_close_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "close_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "delete_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    out.pass = true;
    out.actual = "THIN_C_ABI_RESULT_OK";
    out.notes = "happy path ok + views consistent";
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s006_invalid_arguments_contract() {
    // Tags: UT-ABI-002 (argument validation)
    ScenarioOutcome out{};
    out.id = "S-006";
    out.expected = "THIN_C_ABI_RESULT_INVALID_ARGUMENT for null pointers/handles";

    // 1) create handle with null out ptr
    auto r = thin_c_abi_create_system_actor_handle(nullptr);
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "create_handle(nullptr) => " + code_name(r.code);
        out.notes = "expected invalid_argument";
        return out;
    }

    // 2) destroy handle null
    r = thin_c_abi_destroy_system_actor_handle(nullptr);
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "destroy_handle(nullptr) => " + code_name(r.code);
        out.notes = "expected invalid_argument";
        return out;
    }

    // 3) create mapper with null handle
    thin_c_abi_mapper_id tmp = 0;
    r = thin_c_abi_create_mapper(nullptr, &tmp);
    if (r.code != THIN_C_ABI_RESULT_INVALID_ARGUMENT) {
        out.actual = "create_mapper(null_handle) => " + code_name(r.code);
        out.notes = "expected invalid_argument";
        return out;
    }

    out.pass = true;
    out.actual = "THIN_C_ABI_RESULT_INVALID_ARGUMENT";
    out.notes = "null args rejected across representative endpoints";
    return out;
}

ScenarioOutcome scenario_s007_not_found_on_unknown_ids() {
    // Tags: UT-ADM-002 (unknown id -> not_found), UT-SEG-006 (not_found for missing package/segment paths - partial)
    ScenarioOutcome out{};
    out.id = "S-007";
    out.expected = "THIN_C_ABI_RESULT_NOT_FOUND when operating on unknown ids";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    // Unknown mapper id should be NOT_FOUND for operations that require an existing mapper.
    auto r = thin_c_abi_open_mapper(h, 9999);
    if (r.code != THIN_C_ABI_RESULT_NOT_FOUND) {
        out.actual = "open_mapper(9999) => " + code_name(r.code);
        out.notes = "expected not_found";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_mapper(h, 9999);
    if (r.code != THIN_C_ABI_RESULT_NOT_FOUND) {
        out.actual = "delete_mapper(9999) => " + code_name(r.code);
        out.notes = "expected not_found";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_id sid = 0;
    r = thin_c_abi_create_segmentor(h, 9999, 0, 128, &sid);
    if (r.code != THIN_C_ABI_RESULT_NOT_FOUND) {
        out.actual = "create_segmentor(mapper=9999) => " + code_name(r.code);
        out.notes = "expected not_found";
        destroy_handle_safe(h);
        return out;
    }

    out.pass = true;
    out.actual = "THIN_C_ABI_RESULT_NOT_FOUND";
    out.notes = "unknown ids rejected coherently";
    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s008_blocked_by_children_on_mapper_delete() {
    // Tags: UT-ADM-003 (mapper guarded deletion), UT-MAP-006 (mapper deletion_ready gating)
    ScenarioOutcome out{};
    out.id = "S-008";
    out.expected = "THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN when deleting mapper with child segmentors";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    // Mapper has a segmentor/package => deletion should be blocked.
    auto r = thin_c_abi_delete_mapper(h, mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN);
    out.notes = "delete_mapper while segmentor/package exist";

    // Cleanup to avoid leaking state between scenarios.
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s009_attached_segment_prevents_free() {
    // Tags: UT-SEG-005 (attached segment prevents free)
    ScenarioOutcome out{};
    out.id = "S-009";
    out.expected = "THIN_C_ABI_RESULT_ATTACHED_SEGMENT when freeing an attached segment";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before attached-segment test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed before free test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_ATTACHED_SEGMENT);
    out.notes = "free_segment on attached segment";

    // Cleanup.
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s010_blocked_by_children_on_nonempty_package_delete() {
    // Tags: UT-PKG-003 (package non-empty blocks deletion), UT-SEG-009 (delete_package blocked by children)
    ScenarioOutcome out{};
    out.id = "S-010";
    out.expected = "THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN when deleting a non-empty package";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before package delete test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed before package delete test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN);
    out.notes = "delete_package while membership exists";

    // Cleanup.
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s011_invalid_state_attach_already_attached() {
    // Tags: UT-SEG-008 (attach already-attached -> invalid_state)
    ScenarioOutcome out{};
    out.id = "S-011";
    out.expected = "THIN_C_ABI_RESULT_INVALID_STATE when attaching an already-attached segment to another package";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    thin_c_abi_mapper_id mapper_id = 0;
    thin_c_abi_segmentor_id segmentor_id = 0;
    thin_c_abi_package_id pkg1 = 0;
    std::string err{};
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, pkg1, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_package_id pkg2 = 0;
    auto r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &pkg2);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create second package failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed before attach invalid_state test";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, pkg1, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "first attach failed unexpectedly";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, pkg2, seg);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_STATE);
    out.notes = "attach same segment to second package while attached=1";

    // Cleanup.
    (void)thin_c_abi_detach_segment(h, mapper_id, segmentor_id, pkg1, seg);
    (void)thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, pkg2);
    (void)thin_c_abi_delete_package(h, mapper_id, segmentor_id, pkg1);
    (void)thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    (void)thin_c_abi_close_mapper(h, mapper_id);
    (void)thin_c_abi_delete_mapper(h, mapper_id);

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_s012_query_and_enumeration_consistency() {
    // Tags: UT-ABI-003 (view correctness + query/enumeration consistency)
    ScenarioOutcome out{};
    out.id = "S-012";
    out.expected = "enumeration and query views reflect created entities consistently";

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
    if (!setup_mapper_segmentor_package(h, mapper_id, segmentor_id, package_id, 128, err)) {
        out.actual = "setup_failed";
        out.notes = err;
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg1 = 0;
    thin_c_abi_segment_id seg2 = 0;
    auto r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 8, &seg1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate seg1 failed";
        destroy_handle_safe(h);
        return out;
    }
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 16, &seg2);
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

    // Query package status should show membership_count=2 and empty=0.
    thin_c_abi_package_status_view pkg_view{};
    r = thin_c_abi_query_package(h, mapper_id, segmentor_id, package_id, &pkg_view);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "query_package failed";
        destroy_handle_safe(h);
        return out;
    }

    // Enumeration should include package segments count == 2.
    uint64_t count = 0;
    r = thin_c_abi_enumerate_package_segments_get_count(h, mapper_id, segmentor_id, package_id, &count);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "enumerate_package_segments_get_count failed";
        destroy_handle_safe(h);
        return out;
    }

    const bool ok = (pkg_view.empty == 0U && pkg_view.membership_count == 2U && count == 2U);
    out.pass = ok;

    std::ostringstream oss;
    oss << "pkg.empty=" << pkg_view.empty << ",pkg.membership_count=" << pkg_view.membership_count << ",enum_count=" << count;
    out.actual = oss.str();
    out.notes = "package membership observable via query+enumeration";

    // Cleanup.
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

ScenarioOutcome scenario_s013_configure_backing_mode_after_open_is_rejected() {
    // Tags: UT-MAP-002 (configure after open rejected; exposes spec/impl gap if failing)
    ScenarioOutcome out{};
    out.id = "S-013";
    out.expected = "THIN_C_ABI_RESULT_INVALID_STATE when configuring backing mode after open";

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

    // Spec expectation: changing backing policy after open should be rejected.
    r = thin_c_abi_configure_mapper_backing_mode(h, mapper_id, THIN_C_ABI_BACKING_MODE_FILE_BACKED);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_INVALID_STATE);
    out.notes = "if this fails, bridge is allowing policy change after open (spec/impl gap)";

    // Cleanup.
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
    outcomes.push_back(scenario_h001_happy_path_end_to_end());
    outcomes.push_back(scenario_s001_insufficient_space());
    outcomes.push_back(scenario_s002_duplicate_membership());
    outcomes.push_back(scenario_s003_detach_absent());
    outcomes.push_back(scenario_s004_valid_file_backed_readiness());
    outcomes.push_back(scenario_s005_logging_callback_delivery());
    outcomes.push_back(scenario_s006_invalid_arguments_contract());
    outcomes.push_back(scenario_s007_not_found_on_unknown_ids());
    outcomes.push_back(scenario_s008_blocked_by_children_on_mapper_delete());
    outcomes.push_back(scenario_s009_attached_segment_prevents_free());
    outcomes.push_back(scenario_s010_blocked_by_children_on_nonempty_package_delete());
    outcomes.push_back(scenario_s011_invalid_state_attach_already_attached());
    outcomes.push_back(scenario_s012_query_and_enumeration_consistency());
    outcomes.push_back(scenario_s013_configure_backing_mode_after_open_is_rejected());

    // Keep legacy names (Extensions_*) for compatibility, and also emit E2E names (SharedMemorySystem_E2E_*).
    write_results_csv(out_dir, outcomes, "Extensions_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "Extensions_Scenarios_Summary.csv");
    write_results_csv(out_dir, outcomes, "SharedMemorySystem_E2E_Certification.csv");
    write_summary_csv(out_dir, outcomes, "SharedMemorySystem_E2E_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}
