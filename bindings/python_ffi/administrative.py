"""1. Administrative helper module.
1.1. Declares Python-side helper functions wrapping administrative ABI exports.
"""

from __future__ import annotations

import ctypes

from .result import OperationResult, ResultCode



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))



def create_mapper(handle: object) -> tuple[OperationResult, int]:
    out_mapper = ctypes.c_uint64()
    result = _result_from_raw(handle.lib.thin_c_abi_create_mapper(handle.raw_handle, ctypes.byref(out_mapper)))
    return result, int(out_mapper.value)



def open_mapper(handle: object, mapper_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_open_mapper(handle.raw_handle, mapper_id))



def close_mapper(handle: object, mapper_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_close_mapper(handle.raw_handle, mapper_id))



def delete_mapper(handle: object, mapper_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_delete_mapper(handle.raw_handle, mapper_id))



def configure_mapper_backing_mode(handle: object, mapper_id: int, mode: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_configure_mapper_backing_mode(handle.raw_handle, mapper_id, mode))

