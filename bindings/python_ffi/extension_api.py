from __future__ import annotations
import ctypes

from .result import OperationResult, ResultCode
from .abi_structs import AccessReadinessViewStruct
from .extension_adaptation import adapt_access_readiness
from .logging_callbacks import LoggingCallbackRegistry



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))



def register_error_logger(handle, registry: LoggingCallbackRegistry, sink) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_register_error_logger(handle.raw_handle, registry.bind_error(sink), None))



def register_warning_logger(handle, registry: LoggingCallbackRegistry, sink) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_register_warning_logger(handle.raw_handle, registry.bind_warning(sink), None))



def register_info_logger(handle, registry: LoggingCallbackRegistry, sink) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_register_info_logger(handle.raw_handle, registry.bind_info(sink), None))



def register_debug_logger(handle, registry: LoggingCallbackRegistry, sink) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_register_debug_logger(handle.raw_handle, registry.bind_debug(sink), None))



def query_access_readiness(handle, mapper_id: int):
    raw = AccessReadinessViewStruct()
    result = _result_from_raw(handle.lib.thin_c_abi_query_mapper_access_readiness(handle.raw_handle, mapper_id, ctypes.byref(raw)))
    return result, adapt_access_readiness(raw)

