#ifndef THIN_C_ABI_MANAGERIAL_H
#define THIN_C_ABI_MANAGERIAL_H

#include "thin_c_abi_handles.h"
#include "thin_c_abi_types.h"

/**
 * 1. ABI Usage Assumption
 * 1.1. These exports do not imply concurrent mutation safety in the current stage.
 */

THIN_C_ABI_EXTERN_C_BEGIN

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_segmentor(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_offset_value base_offset,
    thin_c_abi_size_value capacity,
    thin_c_abi_segmentor_id* out_segmentor_id
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_delete_segmentor(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_segmentor_id segmentor_id);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_package(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id* out_package_id
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_delete_package(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id package_id
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_allocate_segment(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_size_value size,
    thin_c_abi_segment_id* out_segment_id
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_free_segment(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_segment_id segment_id
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_attach_segment(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id package_id,
    thin_c_abi_segment_id segment_id
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_detach_segment(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id package_id,
    thin_c_abi_segment_id segment_id
);

THIN_C_ABI_EXTERN_C_END

#endif /* THIN_C_ABI_MANAGERIAL_H */