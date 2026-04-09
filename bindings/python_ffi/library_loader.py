from __future__ import annotations
import ctypes
from .abi_structs import (
    AccessReadinessViewStruct,
    MapperStatusViewStruct,
    PackageStatusViewStruct,
    ResultStruct,
    SegmentStatusViewStruct,
)


def load_library(path: str) -> ctypes.CDLL:
    lib = ctypes.CDLL(path)
    bind_symbols(lib)
    return lib


def bind_symbols(lib: ctypes.CDLL) -> None:
    lib.thin_c_abi_create_system_actor_handle.argtypes = [ctypes.POINTER(ctypes.c_void_p)]
    lib.thin_c_abi_create_system_actor_handle.restype = ResultStruct

    lib.thin_c_abi_destroy_system_actor_handle.argtypes = [ctypes.c_void_p]
    lib.thin_c_abi_destroy_system_actor_handle.restype = ResultStruct

    lib.thin_c_abi_get_system_actor_id.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_get_system_actor_id.restype = ResultStruct

    lib.thin_c_abi_create_mapper.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_create_mapper.restype = ResultStruct
    lib.thin_c_abi_open_mapper.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.thin_c_abi_open_mapper.restype = ResultStruct
    lib.thin_c_abi_close_mapper.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.thin_c_abi_close_mapper.restype = ResultStruct
    lib.thin_c_abi_delete_mapper.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.thin_c_abi_delete_mapper.restype = ResultStruct
    lib.thin_c_abi_configure_mapper_backing_mode.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint32]
    lib.thin_c_abi_configure_mapper_backing_mode.restype = ResultStruct

    lib.thin_c_abi_create_segmentor.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_create_segmentor.restype = ResultStruct
    lib.thin_c_abi_delete_segmentor.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64]
    lib.thin_c_abi_delete_segmentor.restype = ResultStruct
    lib.thin_c_abi_create_package.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_create_package.restype = ResultStruct
    lib.thin_c_abi_delete_package.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64]
    lib.thin_c_abi_delete_package.restype = ResultStruct
    lib.thin_c_abi_allocate_segment.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_allocate_segment.restype = ResultStruct
    lib.thin_c_abi_free_segment.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64]
    lib.thin_c_abi_free_segment.restype = ResultStruct
    lib.thin_c_abi_attach_segment.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64]
    lib.thin_c_abi_attach_segment.restype = ResultStruct
    lib.thin_c_abi_detach_segment.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64]
    lib.thin_c_abi_detach_segment.restype = ResultStruct

    lib.thin_c_abi_query_mapper_state.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.POINTER(MapperStatusViewStruct)]
    lib.thin_c_abi_query_mapper_state.restype = ResultStruct
    lib.thin_c_abi_query_mapper_availability.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint32)]
    lib.thin_c_abi_query_mapper_availability.restype = ResultStruct
    lib.thin_c_abi_query_mapper_access_readiness.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.POINTER(AccessReadinessViewStruct)]
    lib.thin_c_abi_query_mapper_access_readiness.restype = ResultStruct
    lib.thin_c_abi_query_segment_by_id.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(SegmentStatusViewStruct)]
    lib.thin_c_abi_query_segment_by_id.restype = ResultStruct
    lib.thin_c_abi_query_segment_by_offset.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(SegmentStatusViewStruct)]
    lib.thin_c_abi_query_segment_by_offset.restype = ResultStruct
    lib.thin_c_abi_query_package.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(PackageStatusViewStruct)]
    lib.thin_c_abi_query_package.restype = ResultStruct

    lib.thin_c_abi_enumerate_mappers_get_count.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_mappers_get_count.restype = ResultStruct
    lib.thin_c_abi_enumerate_segmentors_get_count.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_segmentors_get_count.restype = ResultStruct
    lib.thin_c_abi_enumerate_packages_get_count.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_packages_get_count.restype = ResultStruct
    lib.thin_c_abi_enumerate_segments_get_count.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_segments_get_count.restype = ResultStruct
    lib.thin_c_abi_enumerate_package_segments_get_count.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_package_segments_get_count.restype = ResultStruct
    lib.thin_c_abi_enumerate_mappers.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_mappers.restype = ResultStruct
    lib.thin_c_abi_enumerate_segmentors.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_segmentors.restype = ResultStruct
    lib.thin_c_abi_enumerate_packages.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_packages.restype = ResultStruct
    lib.thin_c_abi_enumerate_segments.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_segments.restype = ResultStruct
    lib.thin_c_abi_enumerate_package_segments.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_enumerate_package_segments.restype = ResultStruct

    lib.thin_c_abi_create_and_open_mapper.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_create_and_open_mapper.restype = ResultStruct
    lib.thin_c_abi_create_segmentor_and_package.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_create_segmentor_and_package.restype = ResultStruct
    lib.thin_c_abi_allocate_segment_and_attach.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)]
    lib.thin_c_abi_allocate_segment_and_attach.restype = ResultStruct
    lib.thin_c_abi_detach_segment_and_free.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64]
    lib.thin_c_abi_detach_segment_and_free.restype = ResultStruct

    lib.thin_c_abi_register_error_logger.restype = ResultStruct
    lib.thin_c_abi_register_warning_logger.restype = ResultStruct
    lib.thin_c_abi_register_info_logger.restype = ResultStruct
    lib.thin_c_abi_register_debug_logger.restype = ResultStruct

