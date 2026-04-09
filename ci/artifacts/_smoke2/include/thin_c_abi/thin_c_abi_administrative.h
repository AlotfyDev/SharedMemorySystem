#ifndef THIN_C_ABI_ADMINISTRATIVE_H
#define THIN_C_ABI_ADMINISTRATIVE_H

#include "thin_c_abi_handles.h"
#include "thin_c_abi_types.h"

THIN_C_ABI_EXTERN_C_BEGIN

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id* out_mapper_id);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_open_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_close_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_delete_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_configure_mapper_backing_mode(
    thin_c_abi_system_actor_handle handle,
    thin_c_abi_mapper_id mapper_id,
    thin_c_abi_backing_mode mode
);

THIN_C_ABI_EXTERN_C_END

#endif /* THIN_C_ABI_ADMINISTRATIVE_H */