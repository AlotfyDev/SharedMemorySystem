#ifndef THIN_C_ABI_QUERY_H
#define THIN_C_ABI_QUERY_H

#include "thin_c_abi_handles.h"
#include "thin_c_abi_types.h"

THIN_C_ABI_EXTERN_C_BEGIN

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_mapper_state(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_mapper_status_view* out_view
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_mapper_availability(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    uint32_t* out_available
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_mapper_access_readiness(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_access_readiness_view* out_view
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_segment_by_id(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_segment_id segment_id,
    thin_c_abi_segment_status_view* out_view
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_segment_by_offset(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_offset_value offset,
    thin_c_abi_segment_status_view* out_view
);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_query_package(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_segmentor_id segmentor_id,
    thin_c_abi_package_id package_id,
    thin_c_abi_package_status_view* out_view
);

THIN_C_ABI_EXTERN_C_END

#endif /* THIN_C_ABI_QUERY_H */