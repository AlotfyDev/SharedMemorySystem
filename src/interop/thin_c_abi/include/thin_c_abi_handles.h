#ifndef THIN_C_ABI_HANDLES_H
#define THIN_C_ABI_HANDLES_H

#include "thin_c_abi_common.h"
#include "thin_c_abi_result.h"
#include "thin_c_abi_types.h"

THIN_C_ABI_EXTERN_C_BEGIN

typedef struct thin_c_abi_system_actor_handle_s* thin_c_abi_system_actor_handle;

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_system_actor_handle(thin_c_abi_system_actor_handle* out_handle);

THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_destroy_system_actor_handle(thin_c_abi_system_actor_handle handle);

// Returns the stable ActorId corresponding to this handle token.
// Note: callers should treat the handle itself as an opaque token; ActorId is the portable identifier.
THIN_C_ABI_EXPORT thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_get_system_actor_id(thin_c_abi_system_actor_handle handle, thin_c_abi_actor_id* out_id);

THIN_C_ABI_EXTERN_C_END

#endif /* THIN_C_ABI_HANDLES_H */
