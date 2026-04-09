#include "thin_c_abi/thin_c_abi_composed.h"

#include "thin_c_abi_internal_bridge.hpp"

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_and_open_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id* out_mapper_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->create_and_open_mapper(out_mapper_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_segmentor_and_package(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_offset_value base_offset, thin_c_abi_size_value capacity, thin_c_abi_segmentor_id* out_segmentor_id, thin_c_abi_package_id* out_package_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->create_segmentor_and_package(mapper_id, base_offset, capacity, out_segmentor_id, out_package_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_allocate_segment_and_attach(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_package_id package_id, thin_c_abi_size_value size, thin_c_abi_segment_id* out_segment_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->allocate_segment_and_attach(mapper_id, segmentor_id, package_id, size, out_segment_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_detach_segment_and_free(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id, thin_c_abi_package_id package_id, thin_c_abi_segment_id segment_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->detach_segment_and_free(mapper_id, segmentor_id, package_id, segment_id);
}
