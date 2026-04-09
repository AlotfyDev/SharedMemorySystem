from __future__ import annotations
from dataclasses import dataclass
from enum import IntEnum


class LogCategory(IntEnum):
    LIFECYCLE = 1
    ALLOCATION = 2
    MEMBERSHIP = 3
    READINESS = 4
    FILE_BACKING = 5
    QUERY = 6
    ADMINISTRATIVE = 7
    MANAGERIAL = 8
    COMPOSED = 9
    INTEROP = 10


class LogEventCode(IntEnum):
    MAPPER_CREATED = 1
    MAPPER_OPENED = 2
    MAPPER_OPEN_FAILED = 3
    MAPPER_CLOSED = 4
    SEGMENTOR_CREATED = 5
    PACKAGE_CREATED = 6
    SEGMENT_ALLOCATION_SUCCEEDED = 7
    SEGMENT_ALLOCATION_FAILED_INSUFFICIENT_SPACE = 8
    SEGMENT_ATTACH_SUCCEEDED = 9
    SEGMENT_ATTACH_FAILED_DUPLICATE_MEMBERSHIP = 10
    SEGMENT_DETACH_SUCCEEDED = 11
    SEGMENT_DETACH_FAILED_NOT_FOUND = 12
    FILE_BACKING_OPEN_SUCCEEDED = 13
    FILE_BACKING_OPEN_FAILED = 14
    FILE_BACKING_FLUSH_SUCCEEDED = 15
    FILE_BACKING_FLUSH_FAILED = 16
    READINESS_BECAME_READY = 17
    READINESS_BECAME_UNAVAILABLE = 18


@dataclass(frozen=True)
class LogRecord:
    version: int
    category: int
    event_code: int
    timestamp_us: int
    origin_id: int
    mapper_id: int
    segmentor_id: int
    package_id: int
    segment_id: int
    value0: int
    value1: int
    value2: int
    value3: int
    message: str