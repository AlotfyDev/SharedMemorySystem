#include "thin_c_abi/thin_c_abi_enumeration.h"

#include <algorithm>
#include <vector>

#include "thin_c_abi_internal_bridge.hpp"

template <typename T>
static thin_c_abi_result fill_buffer(const std::vector<T>& source, T* buffer, uint64_t* in_out_count) {
    if (in_out_count == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    const uint64_t capacity = *in_out_count;
    *in_out_count = static_cast<uint64_t>(source.size());
    if (buffer == nullptr) return {THIN_C_ABI_RESULT_OK};
    const uint64_t n = std::min<uint64_t>(capacity, static_cast<uint64_t>(source.size()));
    for (uint64_t i = 0; i < n; ++i) buffer[i] = source[static_cast<size_t>(i)];
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_mappers_get_count(thin_c_abi_system_actor_handle handle, uint64_t* out_count) {
    if (handle == nullptr || out_count == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    *out_count = static_cast<uint64_t>(bridge->enumerate_mappers().size());
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segmentors_get_count(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, uint64_t* out_count) {
    if (handle == nullptr || out_count == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    *out_count = static_cast<uint64_t>(bridge->enumerate_segmentors(mapper_id).size());
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_packages_get_count(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, uint64_t* out_count) {
    if (handle == nullptr || out_count == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    *out_count = static_cast<uint64_t>(bridge->enumerate_packages(mapper_id, segmentor_id).size());
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segments_get_count(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, uint64_t* out_count) {
    if (handle == nullptr || out_count == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    *out_count = static_cast<uint64_t>(bridge->enumerate_segments(mapper_id, segmentor_id).size());
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_package_segments_get_count(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_package_id package_id, uint64_t* out_count) {
    if (handle == nullptr || out_count == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    *out_count = static_cast<uint64_t>(bridge->enumerate_package_segments(mapper_id, segmentor_id, package_id).size());
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_mappers(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id* buffer, uint64_t* in_out_count) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return fill_buffer(bridge->enumerate_mappers(), buffer, in_out_count);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segmentors(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id* buffer, uint64_t* in_out_count) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return fill_buffer(bridge->enumerate_segmentors(mapper_id), buffer, in_out_count);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_packages(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_package_id* buffer, uint64_t* in_out_count) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return fill_buffer(bridge->enumerate_packages(mapper_id, segmentor_id), buffer, in_out_count);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segments(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_segment_id* buffer, uint64_t* in_out_count) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return fill_buffer(bridge->enumerate_segments(mapper_id, segmentor_id), buffer, in_out_count);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_package_segments(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_package_id package_id, thin_c_abi_segment_id* buffer, uint64_t* in_out_count) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return fill_buffer(bridge->enumerate_package_segments(mapper_id, segmentor_id, package_id), buffer, in_out_count);
}
