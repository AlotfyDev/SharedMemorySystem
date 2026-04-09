#include "thin_c_abi/thin_c_abi_administrative.h"

#include "thin_c_abi_internal_bridge.hpp"

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id* out_mapper_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->create_mapper(out_mapper_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_open_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->open_mapper(mapper_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_close_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->close_mapper(mapper_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_delete_mapper(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->delete_mapper(mapper_id);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_configure_mapper_backing_mode(thin_c_abi_system_actor_handle handle, thin_c_abi_mapper_id mapper_id, thin_c_abi_backing_mode mode) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->configure_mapper_backing_mode(mapper_id, mode);
}
