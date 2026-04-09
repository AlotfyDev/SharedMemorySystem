#ifndef THIN_C_ABI_ENUMERATION_H
#define THIN_C_ABI_ENUMERATION_H

#include "thin_c_abi_handles.h"
#include "thin_c_abi_types.h"

/**
 * 1. File Purpose
 * 1.1. Declares caller-buffer and two-pass enumeration exports.
 *
 * 2. Feedback Integration
 * 2.1. G3 -> Fully Integrated
 */

THIN_C_ABI_EXTERN_C_BEGIN

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_mappers_get_count(thin_c_abi_system_actor_handle handle, uint64_t* out_count);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segmentors_get_count(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    uint64_t* out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_packages_get_count(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    uint64_t* out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segments_get_count(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    uint64_t* out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_package_segments_get_count(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id package_id,
    uint64_t* out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_mappers(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id* buffer, uint64_t* in_out_count);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segmentors(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id* buffer,
    uint64_t* in_out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_packages(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id* buffer,
    uint64_t* in_out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_segments(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_segment_id* buffer,
    uint64_t* in_out_count
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_enumerate_package_segments(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id package_id,
    thin_c_abi_segment_id* buffer,
    uint64_t* in_out_count
);

THIN_C_ABI_EXTERN_C_END

#endif /* THIN_C_ABI_ENUMERATION_H */