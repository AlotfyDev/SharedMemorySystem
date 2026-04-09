#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../../../orchestration/system_actor/system_actor.hpp"
#include "thin_c_abi/thin_c_abi_logging_contract.h"
#include "thin_c_abi/thin_c_abi_result.h"
#include "thin_c_abi/thin_c_abi_types.h"

namespace thin_c_abi_internal {

// Logging callbacks are outbound-only and must not call back into any thin_c_abi_* entrypoint.
// We enforce this with a thread-local depth counter set while invoking any sink.
inline thread_local std::uint32_t tls_logging_callback_depth = 0;

struct logging_callback_scope final {
    logging_callback_scope() noexcept { ++tls_logging_callback_depth; }
    ~logging_callback_scope() noexcept { --tls_logging_callback_depth; }
    logging_callback_scope(const logging_callback_scope&) = delete;
    logging_callback_scope& operator=(const logging_callback_scope&) = delete;
};

inline bool is_in_logging_callback() noexcept { return tls_logging_callback_depth != 0U; }

class Bridge final {
public:
    Bridge() noexcept = default;

    thin_c_abi_result register_error_logger(shm_error_log_sink_fn sink, void* user_data) noexcept {
        error_sink_ = {sink, user_data};
        return {THIN_C_ABI_RESULT_OK};
    }

    thin_c_abi_result register_warning_logger(shm_warning_log_sink_fn sink, void* user_data) noexcept {
        warning_sink_ = {sink, user_data};
        return {THIN_C_ABI_RESULT_OK};
    }

    thin_c_abi_result register_info_logger(shm_info_log_sink_fn sink, void* user_data) noexcept {
        info_sink_ = {sink, user_data};
        return {THIN_C_ABI_RESULT_OK};
    }

    thin_c_abi_result register_debug_logger(shm_debug_log_sink_fn sink, void* user_data) noexcept {
        debug_sink_ = {sink, user_data};
        return {THIN_C_ABI_RESULT_OK};
    }

    thin_c_abi_result create_mapper(thin_c_abi_mapper_id* out_id) noexcept {
        if (out_id == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto id = next_mapper_id_++;
        const auto result = to_thin(actor_.administrative().create_mapper(id));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            return result;
        }

        mapper_meta_[id] = mapper_meta{THIN_C_ABI_MAPPER_STATE_CREATED_CLOSED, THIN_C_ABI_BACKING_MODE_NONE};
        *out_id = id;
        emit_info(SHM_LOG_CATEGORY_ADMINISTRATIVE, SHM_LOG_EVENT_MAPPER_CREATED, id, id, 0, 0, 0, "mapper created");
        return result;
    }

    thin_c_abi_result open_mapper(thin_c_abi_mapper_id id) noexcept {
        const auto result = to_thin(actor_.administrative().open_mapper(id));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            emit_warning(SHM_LOG_CATEGORY_ADMINISTRATIVE, SHM_LOG_EVENT_MAPPER_OPEN_FAILED, id, id, 0, 0, 0, "mapper open failed");
            return result;
        }

        upsert_mapper_state(id, THIN_C_ABI_MAPPER_STATE_OPENED);
        emit_info(SHM_LOG_CATEGORY_ADMINISTRATIVE, SHM_LOG_EVENT_MAPPER_OPENED, id, id, 0, 0, 0, "mapper opened");
        emit_info(SHM_LOG_CATEGORY_READINESS, SHM_LOG_EVENT_READINESS_BECAME_READY, id, id, 0, 0, 0, "mapper readiness became ready");
        return result;
    }

    thin_c_abi_result close_mapper(thin_c_abi_mapper_id id) noexcept {
        const auto result = to_thin(actor_.administrative().close_mapper(id));
        if (result.code != THIN_C_ABI_RESULT_OK) return result;

        upsert_mapper_state(id, THIN_C_ABI_MAPPER_STATE_CLOSED);
        emit_info(SHM_LOG_CATEGORY_ADMINISTRATIVE, SHM_LOG_EVENT_MAPPER_CLOSED, id, id, 0, 0, 0, "mapper closed");
        emit_info(SHM_LOG_CATEGORY_READINESS, SHM_LOG_EVENT_READINESS_BECAME_UNAVAILABLE, id, id, 0, 0, 0, "mapper readiness became unavailable");
        return result;
    }

    thin_c_abi_result delete_mapper(thin_c_abi_mapper_id id) noexcept {
        const auto result = to_thin(actor_.administrative().delete_mapper(id));
        if (result.code == THIN_C_ABI_RESULT_OK) {
            mapper_meta_.erase(id);
        }
        return result;
    }

    thin_c_abi_result configure_mapper_backing_mode(thin_c_abi_mapper_id id, thin_c_abi_backing_mode mode) noexcept {
        if (root_.find_mapper(id) == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
        // ABI hardening: reject unknown enum values.
        if (mode != THIN_C_ABI_BACKING_MODE_NONE &&
            mode != THIN_C_ABI_BACKING_MODE_MEMORY_ONLY &&
            mode != THIN_C_ABI_BACKING_MODE_FILE_BACKED) {
            return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
        }
        auto& meta = mapper_meta_[id];
        meta.backing_mode = mode;
        if (meta.state == THIN_C_ABI_MAPPER_STATE_UNKNOWN) {
            meta.state = THIN_C_ABI_MAPPER_STATE_CREATED_CLOSED;
        }
        return {THIN_C_ABI_RESULT_OK};
    }

    thin_c_abi_result create_segmentor(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_offset_value base_offset,
        thin_c_abi_size_value capacity,
        thin_c_abi_segmentor_id* out_id) noexcept {
        if (out_id == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto id = next_segmentor_id_++;
        const auto result = to_thin(actor_.managerial().create_segmentor(mapper_id, id, base_offset, capacity));
        if (result.code != THIN_C_ABI_RESULT_OK) return result;

        *out_id = id;
        emit_info(SHM_LOG_CATEGORY_MANAGERIAL, SHM_LOG_EVENT_SEGMENTOR_CREATED, id, mapper_id, id, 0, 0, "segmentor created");
        return result;
    }

    thin_c_abi_result delete_segmentor(thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id seg_id) noexcept {
        return to_thin(actor_.managerial().delete_segmentor(mapper_id, seg_id));
    }

    thin_c_abi_result create_package(thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id seg_id, thin_c_abi_package_id* out_id) noexcept {
        if (out_id == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto id = next_package_id_++;
        const auto result = to_thin(actor_.managerial().create_package(mapper_id, seg_id, id));
        if (result.code != THIN_C_ABI_RESULT_OK) return result;

        *out_id = id;
        emit_info(SHM_LOG_CATEGORY_MANAGERIAL, SHM_LOG_EVENT_PACKAGE_CREATED, id, mapper_id, seg_id, id, 0, "package created");
        return result;
    }

    thin_c_abi_result delete_package(thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id seg_id, thin_c_abi_package_id pkg_id) noexcept {
        return to_thin(actor_.managerial().delete_package(mapper_id, seg_id, pkg_id));
    }

    thin_c_abi_result allocate_segment(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_size_value size,
        thin_c_abi_segment_id* out_id) noexcept {
        if (out_id == nullptr || size == 0U) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto id = next_segment_id_++;
        std::uint64_t out_offset = 0;
        const auto result = to_thin(actor_.managerial().allocate_segment(mapper_id, seg_id, id, size, out_offset));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            if (result.code == THIN_C_ABI_RESULT_INSUFFICIENT_SPACE) {
                emit_warning(SHM_LOG_CATEGORY_ALLOCATION, SHM_LOG_EVENT_SEGMENT_ALLOCATION_FAILED_INSUFFICIENT_SPACE, seg_id, mapper_id, seg_id, 0, 0, "allocation failed: insufficient space");
            }
            return result;
        }

        *out_id = id;
        emit_info(SHM_LOG_CATEGORY_ALLOCATION, SHM_LOG_EVENT_SEGMENT_ALLOCATION_SUCCEEDED, id, mapper_id, seg_id, 0, id, "segment allocated");
        return result;
    }

    thin_c_abi_result free_segment(thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id seg_id, thin_c_abi_segment_id segment_id) noexcept {
        return to_thin(actor_.managerial().free_segment(mapper_id, seg_id, segment_id));
    }

    thin_c_abi_result attach_segment(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_package_id pkg_id,
        thin_c_abi_segment_id segment_id) noexcept {
        const auto result = to_thin(actor_.managerial().attach_segment(mapper_id, seg_id, pkg_id, segment_id));
        if (result.code == THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP) {
            emit_warning(SHM_LOG_CATEGORY_MEMBERSHIP, SHM_LOG_EVENT_SEGMENT_ATTACH_FAILED_DUPLICATE_MEMBERSHIP, segment_id, mapper_id, seg_id, pkg_id, segment_id, "attach failed: duplicate membership");
        } else if (result.code == THIN_C_ABI_RESULT_OK) {
            emit_info(SHM_LOG_CATEGORY_MEMBERSHIP, SHM_LOG_EVENT_SEGMENT_ATTACH_SUCCEEDED, segment_id, mapper_id, seg_id, pkg_id, segment_id, "segment attached");
        }
        return result;
    }

    thin_c_abi_result detach_segment(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_package_id pkg_id,
        thin_c_abi_segment_id segment_id) noexcept {
        const auto result = to_thin(actor_.managerial().detach_segment(mapper_id, seg_id, pkg_id, segment_id));
        if (result.code == THIN_C_ABI_RESULT_NOT_FOUND) {
            emit_warning(SHM_LOG_CATEGORY_MEMBERSHIP, SHM_LOG_EVENT_SEGMENT_DETACH_FAILED_NOT_FOUND, segment_id, mapper_id, seg_id, pkg_id, segment_id, "detach failed: membership not found");
        } else if (result.code == THIN_C_ABI_RESULT_OK) {
            emit_info(SHM_LOG_CATEGORY_MEMBERSHIP, SHM_LOG_EVENT_SEGMENT_DETACH_SUCCEEDED, segment_id, mapper_id, seg_id, pkg_id, segment_id, "segment detached");
        }
        return result;
    }

    thin_c_abi_result create_and_open_mapper(thin_c_abi_mapper_id* out_mapper_id) noexcept {
        if (out_mapper_id == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto id = next_mapper_id_++;
        const auto result = to_thin(actor_.composed().create_and_open_mapper(id));
        if (result.code != THIN_C_ABI_RESULT_OK) return result;

        mapper_meta_[id] = mapper_meta{THIN_C_ABI_MAPPER_STATE_OPENED, THIN_C_ABI_BACKING_MODE_NONE};
        *out_mapper_id = id;
        return result;
    }

    thin_c_abi_result create_segmentor_and_package(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_offset_value base_offset,
        thin_c_abi_size_value capacity,
        thin_c_abi_segmentor_id* out_segmentor_id,
        thin_c_abi_package_id* out_package_id) noexcept {
        if (out_segmentor_id == nullptr || out_package_id == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto sid = next_segmentor_id_++;
        const auto pid = next_package_id_++;
        const auto result = to_thin(actor_.composed().create_segmentor_and_package(mapper_id, sid, base_offset, capacity, pid));
        if (result.code != THIN_C_ABI_RESULT_OK) return result;

        *out_segmentor_id = sid;
        *out_package_id = pid;
        return result;
    }

    thin_c_abi_result allocate_segment_and_attach(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_package_id pkg_id,
        thin_c_abi_size_value size,
        thin_c_abi_segment_id* out_segment_id) noexcept {
        if (out_segment_id == nullptr || size == 0U) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};

        const auto gid = next_segment_id_++;
        std::uint64_t out_offset = 0;
        const auto result = to_thin(actor_.composed().allocate_segment_and_attach(mapper_id, seg_id, pkg_id, gid, size, out_offset));
        if (result.code != THIN_C_ABI_RESULT_OK) return result;

        *out_segment_id = gid;
        return result;
    }

    thin_c_abi_result detach_segment_and_free(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_package_id pkg_id,
        thin_c_abi_segment_id segment_id) noexcept {
        const auto detach_result = to_thin(actor_.managerial().detach_segment(mapper_id, seg_id, pkg_id, segment_id));
        if (detach_result.code != THIN_C_ABI_RESULT_OK) return detach_result;
        return to_thin(actor_.managerial().free_segment(mapper_id, seg_id, segment_id));
    }

    thin_c_abi_mapper_status_view query_mapper_state(thin_c_abi_mapper_id id, thin_c_abi_result* out_result) noexcept {
        thin_c_abi_mapper_status_view out{};
        std::memset(&out, 0, sizeof(out));
        ipc::system_actor::mapper_status_view actor_view{};
        const auto result = to_thin(actor_.query().query_mapper_status(id, actor_view));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            set_out_result(out_result, result.code);
            return out;
        }

        out.id = actor_view.id;
        out.available = actor_view.opened;
        out.deletion_ready = actor_view.deletion_ready;
        out.backing_mode = mapper_backing_mode(id);
        out.state = mapper_state(id, actor_view.opened);

        set_out_result(out_result, THIN_C_ABI_RESULT_OK);
        return out;
    }

    thin_c_abi_access_readiness_view query_mapper_access_readiness(thin_c_abi_mapper_id id, thin_c_abi_result* out_result) noexcept {
        thin_c_abi_access_readiness_view out{};
        std::memset(&out, 0, sizeof(out));
        ipc::system_actor::access_readiness_view actor_view{};
        const auto result = to_thin(actor_.query().query_access_readiness(id, actor_view));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            set_out_result(out_result, result.code);
            return out;
        }

        out.mapper = actor_view.mapper;
        out.mapper_available = actor_view.mapper_available;
        out.backing_ready = actor_view.backing_ready;
        out.owner_model_single_writer = actor_view.owner_model_single_writer;
        out.serialized_mutation_required = actor_view.serialized_mutation_required;

        set_out_result(out_result, THIN_C_ABI_RESULT_OK);
        return out;
    }

    thin_c_abi_segment_status_view query_segment_by_id(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_segment_id segment_id,
        thin_c_abi_result* out_result) noexcept {
        thin_c_abi_segment_status_view out{};
        std::memset(&out, 0, sizeof(out));
        ipc::system_actor::segment_status_view actor_view{};
        const auto result = to_thin(actor_.query().query_segment_by_id(mapper_id, seg_id, segment_id, actor_view));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            set_out_result(out_result, result.code);
            return out;
        }

        out.id = actor_view.id;
        out.offset = actor_view.offset;
        out.size = actor_view.size;
        out.attached = actor_view.attached;
        out.state = actor_view.attached != 0U
            ? THIN_C_ABI_SEGMENT_STATE_ALLOCATED_ATTACHED
            : THIN_C_ABI_SEGMENT_STATE_ALLOCATED_UNATTACHED;

        set_out_result(out_result, THIN_C_ABI_RESULT_OK);
        return out;
    }

    thin_c_abi_segment_status_view query_segment_by_offset(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_offset_value offset,
        thin_c_abi_result* out_result) noexcept {
        thin_c_abi_segment_status_view out{};
        std::memset(&out, 0, sizeof(out));
        ipc::system_actor::segment_status_view actor_view{};
        const auto result = to_thin(actor_.query().query_segment_by_offset(mapper_id, seg_id, offset, actor_view));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            set_out_result(out_result, result.code);
            return out;
        }

        out.id = actor_view.id;
        out.offset = actor_view.offset;
        out.size = actor_view.size;
        out.attached = actor_view.attached;
        out.state = actor_view.attached != 0U
            ? THIN_C_ABI_SEGMENT_STATE_ALLOCATED_ATTACHED
            : THIN_C_ABI_SEGMENT_STATE_ALLOCATED_UNATTACHED;

        set_out_result(out_result, THIN_C_ABI_RESULT_OK);
        return out;
    }

    thin_c_abi_package_status_view query_package(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_package_id pkg_id,
        thin_c_abi_result* out_result) noexcept {
        thin_c_abi_package_status_view out{};
        std::memset(&out, 0, sizeof(out));
        ipc::system_actor::package_status_view actor_view{};
        const auto result = to_thin(actor_.query().query_package(mapper_id, seg_id, pkg_id, actor_view));
        if (result.code != THIN_C_ABI_RESULT_OK) {
            set_out_result(out_result, result.code);
            return out;
        }

        out.id = actor_view.id;
        out.empty = actor_view.empty;
        out.membership_count = actor_view.membership_count;

        set_out_result(out_result, THIN_C_ABI_RESULT_OK);
        return out;
    }

    std::vector<thin_c_abi_mapper_id> enumerate_mappers() noexcept {
        return root_.mapper_ids();
    }

    std::vector<thin_c_abi_segmentor_id> enumerate_segmentors(thin_c_abi_mapper_id mapper_id) noexcept {
        auto* mapper = root_.find_mapper(mapper_id);
        if (mapper == nullptr) return {};
        return mapper->segmentor_ids();
    }

    std::vector<thin_c_abi_package_id> enumerate_packages(thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id seg_id) noexcept {
        auto* mapper = root_.find_mapper(mapper_id);
        if (mapper == nullptr) return {};
        auto* seg = mapper->find_segmentor(seg_id);
        if (seg == nullptr) return {};
        return seg->package_ids();
    }

    std::vector<thin_c_abi_segment_id> enumerate_segments(thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id seg_id) noexcept {
        auto* mapper = root_.find_mapper(mapper_id);
        if (mapper == nullptr) return {};
        auto* seg = mapper->find_segmentor(seg_id);
        if (seg == nullptr) return {};
        return seg->segment_ids();
    }

    std::vector<thin_c_abi_segment_id> enumerate_package_segments(
        thin_c_abi_mapper_id mapper_id,
        thin_c_abi_segmentor_id seg_id,
        thin_c_abi_package_id pkg_id) noexcept {
        auto* mapper = root_.find_mapper(mapper_id);
        if (mapper == nullptr) return {};
        auto* seg = mapper->find_segmentor(seg_id);
        if (seg == nullptr) return {};
        return seg->package_segment_ids(pkg_id);
    }

private:
    template <typename SinkFn>
    struct sink_slot final {
        SinkFn sink{};
        void* user_data{};
    };

    struct mapper_meta final {
        thin_c_abi_mapper_state state{THIN_C_ABI_MAPPER_STATE_UNKNOWN};
        thin_c_abi_backing_mode backing_mode{THIN_C_ABI_BACKING_MODE_NONE};
    };

    static thin_c_abi_result to_thin(const ipc::system_actor::actor_result result) noexcept {
        using arc = ipc::system_actor::actor_result_code;
        switch (result.code) {
            case arc::ok: return {THIN_C_ABI_RESULT_OK};
            case arc::not_found: return {THIN_C_ABI_RESULT_NOT_FOUND};
            case arc::already_exists: return {THIN_C_ABI_RESULT_ALREADY_EXISTS};
            case arc::invalid_argument: return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
            case arc::invalid_state: return {THIN_C_ABI_RESULT_INVALID_STATE};
            case arc::insufficient_space: return {THIN_C_ABI_RESULT_INSUFFICIENT_SPACE};
            case arc::blocked_by_children: return {THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN};
            case arc::mapper_unavailable: return {THIN_C_ABI_RESULT_MAPPER_UNAVAILABLE};
            case arc::backing_unavailable: return {THIN_C_ABI_RESULT_BACKING_UNAVAILABLE};
            case arc::access_not_ready: return {THIN_C_ABI_RESULT_ACCESS_NOT_READY};
            case arc::path_invalid: return {THIN_C_ABI_RESULT_PATH_INVALID};
            case arc::io_failure: return {THIN_C_ABI_RESULT_IO_FAILURE};
            case arc::persistence_unavailable: return {THIN_C_ABI_RESULT_PERSISTENCE_UNAVAILABLE};
            case arc::duplicate_membership: return {THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP};
            case arc::attached_segment: return {THIN_C_ABI_RESULT_ATTACHED_SEGMENT};
            default: return {THIN_C_ABI_RESULT_NOT_IMPLEMENTED};
        }
    }

    static shm_log_record make_record(
        const uint32_t category,
        const uint32_t event_code,
        const uint64_t origin_id,
        const uint64_t mapper_id,
        const uint64_t segmentor_id,
        const uint64_t package_id,
        const uint64_t segment_id,
        const char* message) noexcept {
        shm_log_record record{};
        record.version = 1U;
        record.category = category;
        record.event_code = event_code;
        record.origin_id = origin_id;
        record.mapper_id = mapper_id;
        record.segmentor_id = segmentor_id;
        record.package_id = package_id;
        record.segment_id = segment_id;
        if (message != nullptr) {
            std::snprintf(record.message, sizeof(record.message), "%s", message);
        }
        return record;
    }

    void emit_warning(
        const uint32_t category,
        const uint32_t event_code,
        const uint64_t origin_id,
        const uint64_t mapper_id,
        const uint64_t segmentor_id,
        const uint64_t package_id,
        const uint64_t segment_id,
        const char* message) noexcept {
        if (warning_sink_.sink == nullptr) return;
        auto record = make_record(category, event_code, origin_id, mapper_id, segmentor_id, package_id, segment_id, message);
        logging_callback_scope scope{};
        warning_sink_.sink(&record, warning_sink_.user_data);
    }

    void emit_info(
        const uint32_t category,
        const uint32_t event_code,
        const uint64_t origin_id,
        const uint64_t mapper_id,
        const uint64_t segmentor_id,
        const uint64_t package_id,
        const uint64_t segment_id,
        const char* message) noexcept {
        if (info_sink_.sink == nullptr) return;
        auto record = make_record(category, event_code, origin_id, mapper_id, segmentor_id, package_id, segment_id, message);
        logging_callback_scope scope{};
        info_sink_.sink(&record, info_sink_.user_data);
    }

    void set_out_result(thin_c_abi_result* out_result, const uint32_t code) const noexcept {
        if (out_result == nullptr) return;
        out_result->code = code;
    }

    void upsert_mapper_state(const thin_c_abi_mapper_id id, const thin_c_abi_mapper_state state) noexcept {
        auto& meta = mapper_meta_[id];
        meta.state = state;
    }

    thin_c_abi_mapper_state mapper_state(const thin_c_abi_mapper_id id, const std::uint32_t opened) const noexcept {
        const auto it = mapper_meta_.find(id);
        if (it != mapper_meta_.end() && it->second.state != THIN_C_ABI_MAPPER_STATE_UNKNOWN) {
            return it->second.state;
        }
        return opened != 0U ? THIN_C_ABI_MAPPER_STATE_OPENED : THIN_C_ABI_MAPPER_STATE_CLOSED;
    }

    thin_c_abi_backing_mode mapper_backing_mode(const thin_c_abi_mapper_id id) const noexcept {
        const auto it = mapper_meta_.find(id);
        return it == mapper_meta_.end() ? THIN_C_ABI_BACKING_MODE_NONE : it->second.backing_mode;
    }

    sink_slot<shm_error_log_sink_fn> error_sink_{};
    sink_slot<shm_warning_log_sink_fn> warning_sink_{};
    sink_slot<shm_info_log_sink_fn> info_sink_{};
    sink_slot<shm_debug_log_sink_fn> debug_sink_{};

    ipc::physical_core::CentralAdmin root_{};
    ipc::system_actor::system_actor actor_{root_};

    std::unordered_map<thin_c_abi_mapper_id, mapper_meta> mapper_meta_{};
    thin_c_abi_mapper_id next_mapper_id_{1};
    thin_c_abi_segmentor_id next_segmentor_id_{1};
    thin_c_abi_package_id next_package_id_{1};
    thin_c_abi_segment_id next_segment_id_{1};
};

} // namespace thin_c_abi_internal

// Private handle token used by the Thin C ABI wrapper translation units.
// It carries only an ActorId; the in-process System Actor/Bridge state is owned by the Registry below.
struct thin_c_abi_system_actor_handle_s {
    thin_c_abi_actor_id actor_id{0};
};

namespace thin_c_abi_internal {

// Global in-process registry: maps externally-held Actor tokens/ids to the owning Bridge/Actor state.
// This keeps the Thin C ABI "transport thin": callers hold ids only; the in-process side owns resources.
class Registry final {
public:
    thin_c_abi_actor_id create_actor() {
        const auto id = next_id_.fetch_add(1, std::memory_order_relaxed);
        std::lock_guard<std::mutex> lock(mu_);
        bridges_.emplace(id, std::make_unique<Bridge>());
        return id;
    }

    void destroy_actor(const thin_c_abi_actor_id id) {
        std::lock_guard<std::mutex> lock(mu_);
        bridges_.erase(id);
    }

    Bridge* try_get(const thin_c_abi_actor_id id) noexcept {
        std::lock_guard<std::mutex> lock(mu_);
        const auto it = bridges_.find(id);
        return it == bridges_.end() ? nullptr : it->second.get();
    }

private:
    std::mutex mu_{};
    std::unordered_map<thin_c_abi_actor_id, std::unique_ptr<Bridge>> bridges_{};
    std::atomic<thin_c_abi_actor_id> next_id_{1};
};

inline Registry& registry() noexcept {
    static Registry r{};
    return r;
}

inline Bridge* try_get_bridge(thin_c_abi_system_actor_handle_s* handle) noexcept {
    if (handle == nullptr) return nullptr;
    return registry().try_get(handle->actor_id);
}

} // namespace thin_c_abi_internal
