#include "thin_c_abi/thin_c_abi_query.h"

#include <cstring>

#include "thin_c_abi_internal_bridge.hpp"

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_mapper_state(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_mapper_status_view* out_view) {
    if (handle == nullptr || out_view == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    thin_c_abi_result result{};
    const auto tmp = bridge->query_mapper_state(mapper_id, &result);
    std::memcpy(out_view, &tmp, sizeof(tmp));
    return result;
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_mapper_availability(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, uint32_t* out_available) {
    if (handle == nullptr || out_available == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    thin_c_abi_result result{};
    const auto view = bridge->query_mapper_state(mapper_id, &result);
    *out_available = view.available;
    return result;
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_mapper_access_readiness(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_access_readiness_view* out_view) {
    if (handle == nullptr || out_view == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    thin_c_abi_result result{};
    const auto tmp = bridge->query_mapper_access_readiness(mapper_id, &result);
    std::memcpy(out_view, &tmp, sizeof(tmp));
    return result;
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_segment_by_id(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_segment_id segment_id, thin_c_abi_segment_status_view* out_view) {
    if (handle == nullptr || out_view == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    thin_c_abi_result result{};
    const auto tmp = bridge->query_segment_by_id(mapper_id, segmentor_id, segment_id, &result);
    std::memcpy(out_view, &tmp, sizeof(tmp));
    return result;
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_segment_by_offset(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_offset_value offset, thin_c_abi_segment_status_view* out_view) {
    if (handle == nullptr || out_view == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    thin_c_abi_result result{};
    const auto tmp = bridge->query_segment_by_offset(mapper_id, segmentor_id, offset, &result);
    std::memcpy(out_view, &tmp, sizeof(tmp));
    return result;
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_package(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_package_id package_id, thin_c_abi_package_status_view* out_view) {
    if (handle == nullptr || out_view == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    thin_c_abi_result result{};
    const auto tmp = bridge->query_package(mapper_id, segmentor_id, package_id, &result);
    std::memcpy(out_view, &tmp, sizeof(tmp));
    return result;
}
