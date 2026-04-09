"""1. Managerial helper module.
1.1. Declares Python-side helper functions wrapping managerial ABI exports.
"""

from __future__ import annotations

import ctypes

from .result import OperationResult, ResultCode



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))



def create_segmentor(handle: object, mapper_id: int, base_offset: int, capacity: int) -> tuple[OperationResult, int]:
    out_segmentor = ctypes.c_uint64()
    result = _result_from_raw(handle.lib.thin_c_abi_create_segmentor(handle.raw_handle, mapper_id, base_offset, capacity, ctypes.byref(out_segmentor)))
    return result, int(out_segmentor.value)



def delete_segmentor(handle: object, mapper_id: int, segmentor_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_delete_segmentor(handle.raw_handle, mapper_id, segmentor_id))



def create_package(handle: object, mapper_id: int, segmentor_id: int) -> tuple[OperationResult, int]:
    out_package = ctypes.c_uint64()
    result = _result_from_raw(handle.lib.thin_c_abi_create_package(handle.raw_handle, mapper_id, segmentor_id, ctypes.byref(out_package)))
    return result, int(out_package.value)



def delete_package(handle: object, mapper_id: int, segmentor_id: int, package_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_delete_package(handle.raw_handle, mapper_id, segmentor_id, package_id))



def allocate_segment(handle: object, mapper_id: int, segmentor_id: int, size: int) -> tuple[OperationResult, int]:
    out_segment = ctypes.c_uint64()
    result = _result_from_raw(handle.lib.thin_c_abi_allocate_segment(handle.raw_handle, mapper_id, segmentor_id, size, ctypes.byref(out_segment)))
    return result, int(out_segment.value)



def free_segment(handle: object, mapper_id: int, segmentor_id: int, segment_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_free_segment(handle.raw_handle, mapper_id, segmentor_id, segment_id))



def attach_segment(handle: object, mapper_id: int, segmentor_id: int, package_id: int, segment_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_attach_segment(handle.raw_handle, mapper_id, segmentor_id, package_id, segment_id))



def detach_segment(handle: object, mapper_id: int, segmentor_id: int, package_id: int, segment_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_detach_segment(handle.raw_handle, mapper_id, segmentor_id, package_id, segment_id))

