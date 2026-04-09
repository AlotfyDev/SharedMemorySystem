#include "thin_c_abi/thin_c_abi_handles.h"
#include "thin_c_abi/thin_c_abi_logging_contract.h"

#include <new>

#include "thin_c_abi_internal_bridge.hpp"

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_create_system_actor_handle(thin_c_abi_system_actor_handle* out_handle) {
    if (out_handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    try {
        auto* h = new thin_c_abi_system_actor_handle_s{};
        h->actor_id = thin_c_abi_internal::registry().create_actor();
        *out_handle = h;
        return {THIN_C_ABI_RESULT_OK};
    } catch (...) {
        return {THIN_C_ABI_RESULT_INVALID_STATE};
    }
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_destroy_system_actor_handle(thin_c_abi_system_actor_handle handle) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    // Best-effort cleanup. Even if the id is invalid, we still delete the token.
    if (handle->actor_id != 0) {
        thin_c_abi_internal::registry().destroy_actor(handle->actor_id);
    }
    delete handle;
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_get_system_actor_id(thin_c_abi_system_actor_handle handle, thin_c_abi_actor_id* out_id) {
    if (handle == nullptr || out_id == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    *out_id = handle->actor_id;
    return {THIN_C_ABI_RESULT_OK};
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_register_error_logger(thin_c_abi_system_actor_handle handle, shm_error_log_sink_fn sink, void* user_data) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->register_error_logger(sink, user_data);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_register_warning_logger(thin_c_abi_system_actor_handle handle, shm_warning_log_sink_fn sink, void* user_data) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->register_warning_logger(sink, user_data);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_register_info_logger(thin_c_abi_system_actor_handle handle, shm_info_log_sink_fn sink, void* user_data) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->register_info_logger(sink, user_data);
}

extern "C" thin_c_abi_result THIN_C_ABI_CALL
thin_c_abi_register_debug_logger(thin_c_abi_system_actor_handle handle, shm_debug_log_sink_fn sink, void* user_data) {
    if (handle == nullptr) return {THIN_C_ABI_RESULT_INVALID_ARGUMENT};
    if (thin_c_abi_internal::is_in_logging_callback()) return {THIN_C_ABI_RESULT_REENTRANCY_VIOLATION};
    auto* bridge = thin_c_abi_internal::try_get_bridge(handle);
    if (bridge == nullptr) return {THIN_C_ABI_RESULT_NOT_FOUND};
    return bridge->register_debug_logger(sink, user_data);
}
