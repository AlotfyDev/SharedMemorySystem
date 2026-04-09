from __future__ import annotations
import ctypes


class ResultStruct(ctypes.Structure):
    _fields_ = [("code", ctypes.c_uint32)]


class MapperStatusViewStruct(ctypes.Structure):
    _fields_ = [
        ("id", ctypes.c_uint64),
        ("state", ctypes.c_uint32),
        ("available", ctypes.c_uint32),
        ("deletion_ready", ctypes.c_uint32),
        ("backing_mode", ctypes.c_uint32),
    ]


class AccessReadinessViewStruct(ctypes.Structure):
    _fields_ = [
        ("mapper", ctypes.c_uint64),
        ("mapper_available", ctypes.c_uint32),
        ("backing_ready", ctypes.c_uint32),
        ("owner_model_single_writer", ctypes.c_uint32),
        ("serialized_mutation_required", ctypes.c_uint32),
    ]


class SegmentStatusViewStruct(ctypes.Structure):
    _fields_ = [
        ("id", ctypes.c_uint64),
        ("offset", ctypes.c_uint64),
        ("size", ctypes.c_uint64),
        ("state", ctypes.c_uint32),
        ("attached", ctypes.c_uint32),
    ]


class PackageStatusViewStruct(ctypes.Structure):
    _fields_ = [
        ("id", ctypes.c_uint64),
        ("empty", ctypes.c_uint32),
        ("membership_count", ctypes.c_uint64),
    ]


class LogRecordStruct(ctypes.Structure):
    _fields_ = [
        ("version", ctypes.c_uint32),
        ("category", ctypes.c_uint32),
        ("event_code", ctypes.c_uint32),
        ("timestamp_us", ctypes.c_uint64),
        ("origin_id", ctypes.c_uint64),
        ("mapper_id", ctypes.c_uint64),
        ("segmentor_id", ctypes.c_uint64),
        ("package_id", ctypes.c_uint64),
        ("segment_id", ctypes.c_uint64),
        ("value0", ctypes.c_int64),
        ("value1", ctypes.c_int64),
        ("value2", ctypes.c_int64),
        ("value3", ctypes.c_int64),
        ("message", ctypes.c_char * 256),
    ]
