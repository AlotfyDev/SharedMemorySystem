"""1. Query helper module.
1.1. Declares Python-side query helpers and view projections.
"""

from __future__ import annotations

import ctypes

from .result import OperationResult, ResultCode
from .abi_structs import (
    AccessReadinessViewStruct,
    MapperStatusViewStruct,
    PackageStatusViewStruct,
    SegmentStatusViewStruct,
)
from .views import (
    AccessReadinessView,
    MapperStatusView,
    PackageStatusView,
    SegmentStatusView,
)



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))



def query_mapper_state(handle: object, mapper_id: int) -> tuple[OperationResult, MapperStatusView]:
    raw = MapperStatusViewStruct()
    result = _result_from_raw(handle.lib.thin_c_abi_query_mapper_state(handle.raw_handle, mapper_id, ctypes.byref(raw)))
    return result, MapperStatusView(int(raw.id), int(raw.state), int(raw.available), int(raw.deletion_ready), int(raw.backing_mode))



def query_mapper_availability(handle: object, mapper_id: int) -> tuple[OperationResult, bool]:
    out_available = ctypes.c_uint32()
    result = _result_from_raw(handle.lib.thin_c_abi_query_mapper_availability(handle.raw_handle, mapper_id, ctypes.byref(out_available)))
    return result, bool(out_available.value)



def query_mapper_access_readiness(handle: object, mapper_id: int) -> tuple[OperationResult, AccessReadinessView]:
    raw = AccessReadinessViewStruct()
    result = _result_from_raw(handle.lib.thin_c_abi_query_mapper_access_readiness(handle.raw_handle, mapper_id, ctypes.byref(raw)))
    return result, AccessReadinessView(
        int(raw.mapper),
        int(raw.mapper_available),
        int(raw.backing_ready),
        int(raw.owner_model_single_writer),
        int(raw.serialized_mutation_required),
    )



def query_segment_by_id(handle: object, mapper_id: int, segmentor_id: int, segment_id: int) -> tuple[OperationResult, SegmentStatusView]:
    raw = SegmentStatusViewStruct()
    result = _result_from_raw(handle.lib.thin_c_abi_query_segment_by_id(handle.raw_handle, mapper_id, segmentor_id, segment_id, ctypes.byref(raw)))
    return result, SegmentStatusView(int(raw.id), int(raw.offset), int(raw.size), int(raw.state), int(raw.attached))



def query_segment_by_offset(handle: object, mapper_id: int, segmentor_id: int, offset: int) -> tuple[OperationResult, SegmentStatusView]:
    raw = SegmentStatusViewStruct()
    result = _result_from_raw(handle.lib.thin_c_abi_query_segment_by_offset(handle.raw_handle, mapper_id, segmentor_id, offset, ctypes.byref(raw)))
    return result, SegmentStatusView(int(raw.id), int(raw.offset), int(raw.size), int(raw.state), int(raw.attached))



def query_package(handle: object, mapper_id: int, segmentor_id: int, package_id: int) -> tuple[OperationResult, PackageStatusView]:
    raw = PackageStatusViewStruct()
    result = _result_from_raw(handle.lib.thin_c_abi_query_package(handle.raw_handle, mapper_id, segmentor_id, package_id, ctypes.byref(raw)))
    return result, PackageStatusView(int(raw.id), int(raw.empty), int(raw.membership_count))

