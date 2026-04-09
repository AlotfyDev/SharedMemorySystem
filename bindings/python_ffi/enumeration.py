"""1. Enumeration helper module.
1.1. Declares Python-side enumeration helpers aligned with ABI two-pass pattern.
"""

from __future__ import annotations

import ctypes

from .result import OperationResult, ResultCode



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))



def _enumerate(lib, count_fn_name: str, fill_fn_name: str, *prefix_args: int) -> tuple[OperationResult, list[int]]:
    out_count = ctypes.c_uint64()
    count_result = _result_from_raw(getattr(lib, count_fn_name)(*prefix_args, ctypes.byref(out_count)))
    if not count_result.ok:
        return count_result, []
    if out_count.value == 0:
        return count_result, []
    buffer = (ctypes.c_uint64 * out_count.value)()
    in_out_count = ctypes.c_uint64(out_count.value)
    fill_result = _result_from_raw(getattr(lib, fill_fn_name)(*prefix_args, buffer, ctypes.byref(in_out_count)))
    return fill_result, [int(buffer[i]) for i in range(in_out_count.value)]



def enumerate_mappers(handle: object) -> tuple[OperationResult, list[int]]:
    return _enumerate(handle.lib, 'thin_c_abi_enumerate_mappers_get_count', 'thin_c_abi_enumerate_mappers', handle.raw_handle)



def enumerate_segmentors(handle: object, mapper_id: int) -> tuple[OperationResult, list[int]]:
    return _enumerate(handle.lib, 'thin_c_abi_enumerate_segmentors_get_count', 'thin_c_abi_enumerate_segmentors', handle.raw_handle, mapper_id)



def enumerate_packages(handle: object, mapper_id: int, segmentor_id: int) -> tuple[OperationResult, list[int]]:
    return _enumerate(handle.lib, 'thin_c_abi_enumerate_packages_get_count', 'thin_c_abi_enumerate_packages', handle.raw_handle, mapper_id, segmentor_id)



def enumerate_segments(handle: object, mapper_id: int, segmentor_id: int) -> tuple[OperationResult, list[int]]:
    return _enumerate(handle.lib, 'thin_c_abi_enumerate_segments_get_count', 'thin_c_abi_enumerate_segments', handle.raw_handle, mapper_id, segmentor_id)



def enumerate_package_segments(handle: object, mapper_id: int, segmentor_id: int, package_id: int) -> tuple[OperationResult, list[int]]:
    return _enumerate(handle.lib, 'thin_c_abi_enumerate_package_segments_get_count', 'thin_c_abi_enumerate_package_segments', handle.raw_handle, mapper_id, segmentor_id, package_id)

