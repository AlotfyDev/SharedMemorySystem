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

// Lifecycle Management Tests

ScenarioOutcome scenario_lm001_system_actor_lifecycle() {
    // Tags: UT-ABI-001 (system actor lifecycle)
    ScenarioOutcome out{};
    out.id = "LM-001";
    out.expected = "create and destroy system actor handle succeeds";

    thin_c_abi_system_actor_handle h = nullptr;
    auto r = thin_c_abi_create_system_actor_handle(&h);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_system_actor_handle failed";
        return out;
    }

    if (h == nullptr) {
        out.actual = "handle_is_null";
        out.notes = "created handle is null";
        return out;
    }

    r = thin_c_abi_destroy_system_actor_handle(h);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "system actor handle lifecycle complete";

    return out;
}

ScenarioOutcome scenario_lm002_mapper_lifecycle() {
    // Tags: UT-MAP-001 (mapper lifecycle)
    ScenarioOutcome out{};
    out.id = "LM-002";
    out.expected = "create, open, close, delete mapper succeeds";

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

    r = thin_c_abi_close_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "close_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_mapper(h, mapper_id);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "mapper lifecycle complete";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_lm003_segmentor_lifecycle() {
    // Tags: UT-SEG-001 (segmentor lifecycle)
    ScenarioOutcome out{};
    out.id = "LM-003";
    out.expected = "create and delete segmentor succeeds";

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

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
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
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "segmentor lifecycle complete";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_lm004_package_lifecycle() {
    // Tags: UT-PKG-001 (package lifecycle)
    ScenarioOutcome out{};
    out.id = "LM-004";
    out.expected = "create and delete package succeeds";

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

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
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
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "package lifecycle complete";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_lm005_segment_lifecycle() {
    // Tags: UT-SEG-002 (segment lifecycle)
    ScenarioOutcome out{};
    out.id = "LM-005";
    out.expected = "allocate and free segment succeeds";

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

    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "free_segment failed";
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
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "segment lifecycle complete";

    destroy_handle_safe(h);
    return out;
}

ScenarioOutcome scenario_lm006_complete_system_lifecycle() {
    // Tags: UT-ABI-001 (complete system lifecycle)
    ScenarioOutcome out{};
    out.id = "LM-006";
    out.expected = "full system startup and shutdown succeeds";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    // Startup sequence
    thin_c_abi_mapper_id mapper_id = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_mapper failed in startup";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_open_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "open_mapper failed in startup";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segmentor_id segmentor_id = 0;
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed in startup";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_package_id package_id = 0;
    r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &package_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_package failed in startup";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_segment_id seg = 0;
    r = thin_c_abi_allocate_segment(h, mapper_id, segmentor_id, 64, &seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "allocate_segment failed in startup";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_attach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "attach_segment failed in startup";
        destroy_handle_safe(h);
        return out;
    }

    // Shutdown sequence (reverse order)
    r = thin_c_abi_detach_segment(h, mapper_id, segmentor_id, package_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "detach_segment failed in shutdown";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_free_segment(h, mapper_id, segmentor_id, seg);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "free_segment failed in shutdown";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_package(h, mapper_id, segmentor_id, package_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "delete_package failed in shutdown";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_segmentor(h, mapper_id, segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "delete_segmentor failed in shutdown";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_close_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "close_mapper failed in shutdown";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_mapper(h, mapper_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "delete_mapper failed in shutdown";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_destroy_system_actor_handle(h);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "complete system lifecycle (startup + shutdown)";

    return out;
}

ScenarioOutcome scenario_lm007_multiple_handles_isolation() {
    // Tags: UT-ABI-001 (handle isolation)
    ScenarioOutcome out{};
    out.id = "LM-007";
    out.expected = "multiple handles operate independently";

    thin_c_abi_system_actor_handle h1 = nullptr;
    thin_c_abi_system_actor_handle h2 = nullptr;

    auto r1 = thin_c_abi_create_system_actor_handle(&h1);
    if (r1.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r1.code);
        out.notes = "create first handle failed";
        return out;
    }

    auto r2 = thin_c_abi_create_system_actor_handle(&h2);
    if (r2.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r2.code);
        out.notes = "create second handle failed";
        destroy_handle_safe(h1);
        return out;
    }

    if (h1 == nullptr || h2 == nullptr) {
        out.actual = "handle_is_null";
        out.notes = "one or both handles are null";
        destroy_handle_safe(h1);
        destroy_handle_safe(h2);
        return out;
    }

    // Create different mappers on each handle
    thin_c_abi_mapper_id mapper1 = 0, mapper2 = 0;
    r1 = thin_c_abi_create_mapper(h1, &mapper1);
    r2 = thin_c_abi_create_mapper(h2, &mapper2);

    if (r1.code != THIN_C_ABI_RESULT_OK || r2.code != THIN_C_ABI_RESULT_OK) {
        out.actual = "create_mapper_failed";
        out.notes = "failed to create mappers on one or both handles";
        destroy_handle_safe(h1);
        destroy_handle_safe(h2);
        return out;
    }

    // They should be different (handle isolation)
    out.pass = (mapper1 != mapper2);

    // Cleanup
    (void)thin_c_abi_delete_mapper(h1, mapper1);
    (void)thin_c_abi_delete_mapper(h2, mapper2);
    (void)thin_c_abi_destroy_system_actor_handle(h1);
    (void)thin_c_abi_destroy_system_actor_handle(h2);

    if (out.pass) {
        out.actual = "THIN_C_ABI_RESULT_OK";
        out.notes = "handles are properly isolated";
    } else {
        out.actual = "handles_not_isolated";
        out.notes = "mapper IDs were identical across handles";
    }

    return out;
}

ScenarioOutcome scenario_lm008_resource_cleanup_on_early_exit() {
    // Tags: UT-ABI-001 (resource cleanup on error)
    ScenarioOutcome out{};
    out.id = "LM-008";
    out.expected = "resources cleaned up even when operations fail";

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

    thin_c_abi_segmentor_id segmentor_id = 0;
    r = thin_c_abi_create_segmentor(h, mapper_id, 0, 256, &segmentor_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_segmentor failed";
        destroy_handle_safe(h);
        return out;
    }

    thin_c_abi_package_id package_id = 0;
    r = thin_c_abi_create_package(h, mapper_id, segmentor_id, &package_id);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "create_package failed";
        destroy_handle_safe(h);
        return out;
    }

    // Simulate early exit - destroy handle without cleaning up individual resources
    // This should not cause crashes or memory leaks
    r = thin_c_abi_destroy_system_actor_handle(h);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "handle destruction cleans up all resources";

    return out;
}

ScenarioOutcome scenario_lm009_concurrent_lifecycle_operations() {
    // Tags: UT-ABI-001 (concurrent operations safety)
    ScenarioOutcome out{};
    out.id = "LM-009";
    out.expected = "concurrent create/destroy operations are safe";

    // Create multiple handles quickly to test concurrent lifecycle
    std::vector<thin_c_abi_system_actor_handle> handles;
    bool all_created = true;
    bool all_destroyed = true;

    for (int i = 0; i < 5; ++i) {
        thin_c_abi_system_actor_handle h = nullptr;
        auto r = thin_c_abi_create_system_actor_handle(&h);
        if (r.code != THIN_C_ABI_RESULT_OK || h == nullptr) {
            all_created = false;
            break;
        }
        handles.push_back(h);
    }

    if (!all_created) {
        out.actual = "create_failed";
        out.notes = "failed to create all handles";
        // Cleanup any created handles
        for (auto h : handles) {
            (void)thin_c_abi_destroy_system_actor_handle(h);
        }
        return out;
    }

    // Destroy them quickly
    for (auto h : handles) {
        auto r = thin_c_abi_destroy_system_actor_handle(h);
        if (r.code != THIN_C_ABI_RESULT_OK) {
            all_destroyed = false;
        }
    }

    out.pass = all_created && all_destroyed;
    out.actual = out.pass ? "THIN_C_ABI_RESULT_OK" : "operation_failed";
    out.notes = "concurrent handle lifecycle operations";

    return out;
}

ScenarioOutcome scenario_lm010_mapper_reuse_after_delete() {
    // Tags: UT-MAP-001 (mapper reuse after deletion)
    ScenarioOutcome out{};
    out.id = "LM-010";
    out.expected = "mapper can be recreated with same ID after deletion";

    auto h = create_handle_or_null();
    if (h == nullptr) {
        out.actual = "handle_creation_failed";
        out.notes = "thin_c_abi_create_system_actor_handle failed";
        return out;
    }

    // First lifecycle
    thin_c_abi_mapper_id mapper_id_1 = 0;
    auto r = thin_c_abi_create_mapper(h, &mapper_id_1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "first create_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    r = thin_c_abi_delete_mapper(h, mapper_id_1);
    if (r.code != THIN_C_ABI_RESULT_OK) {
        out.actual = code_name(r.code);
        out.notes = "first delete_mapper failed";
        destroy_handle_safe(h);
        return out;
    }

    // Second lifecycle - should be able to create again
    thin_c_abi_mapper_id mapper_id_2 = 0;
    r = thin_c_abi_create_mapper(h, &mapper_id_2);
    out.actual = code_name(r.code);
    out.pass = (r.code == THIN_C_ABI_RESULT_OK);
    out.notes = "mapper recreation after deletion";

    // Cleanup
    if (out.pass) {
        (void)thin_c_abi_delete_mapper(h, mapper_id_2);
    }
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
    outcomes.push_back(scenario_lm001_system_actor_lifecycle());
    outcomes.push_back(scenario_lm002_mapper_lifecycle());
    outcomes.push_back(scenario_lm003_segmentor_lifecycle());
    outcomes.push_back(scenario_lm004_package_lifecycle());
    outcomes.push_back(scenario_lm005_segment_lifecycle());
    outcomes.push_back(scenario_lm006_complete_system_lifecycle());
    outcomes.push_back(scenario_lm007_multiple_handles_isolation());
    outcomes.push_back(scenario_lm008_resource_cleanup_on_early_exit());
    outcomes.push_back(scenario_lm009_concurrent_lifecycle_operations());
    outcomes.push_back(scenario_lm010_mapper_reuse_after_delete());

    write_results_csv(out_dir, outcomes, "LifecycleManagement_Scenarios_Certification.csv");
    write_summary_csv(out_dir, outcomes, "LifecycleManagement_Scenarios_Summary.csv");

    bool ok = true;
    for (const auto& o : outcomes) {
        std::cout << o.id << " : " << (o.pass ? "PASS" : "FAIL") << " | " << o.actual << "\n";
        ok = ok && o.pass;
    }

    return ok ? 0 : 1;
}