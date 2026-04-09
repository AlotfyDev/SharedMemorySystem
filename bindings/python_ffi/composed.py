"""1. Composed helper module.
1.1. Declares Python-side composed-operation helpers.
"""

from __future__ import annotations

import ctypes

from .result import OperationResult, ResultCode



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))



def create_and_open_mapper(handle: object) -> tuple[OperationResult, int]:
    out_mapper = ctypes.c_uint64()
    result = _result_from_raw(handle.lib.thin_c_abi_create_and_open_mapper(handle.raw_handle, ctypes.byref(out_mapper)))
    return result, int(out_mapper.value)



def create_segmentor_and_package(handle: object, mapper_id: int, base_offset: int, capacity: int) -> tuple[OperationResult, tuple[int, int]]:
    out_segmentor = ctypes.c_uint64()
    out_package = ctypes.c_uint64()
    result = _result_from_raw(
        handle.lib.thin_c_abi_create_segmentor_and_package(
            handle.raw_handle,
            mapper_id,
            base_offset,
            capacity,
            ctypes.byref(out_segmentor),
            ctypes.byref(out_package),
        )
    )
    return result, (int(out_segmentor.value), int(out_package.value))



def allocate_segment_and_attach(handle: object, mapper_id: int, segmentor_id: int, package_id: int, size: int) -> tuple[OperationResult, int]:
    out_segment = ctypes.c_uint64()
    result = _result_from_raw(
        handle.lib.thin_c_abi_allocate_segment_and_attach(
            handle.raw_handle,
            mapper_id,
            segmentor_id,
            package_id,
            size,
            ctypes.byref(out_segment),
        )
    )
    return result, int(out_segment.value)



def detach_segment_and_free(handle: object, mapper_id: int, segmentor_id: int, package_id: int, segment_id: int) -> OperationResult:
    return _result_from_raw(handle.lib.thin_c_abi_detach_segment_and_free(handle.raw_handle, mapper_id, segmentor_id, package_id, segment_id))

