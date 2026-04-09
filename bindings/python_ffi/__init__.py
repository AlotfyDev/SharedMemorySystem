"""1. Python FFI package initializer."""

from .library_loader import load_library, bind_symbols
from .result import ResultCode, OperationResult, ThinCAbiError, raise_for_result
from .views import (
    MapperStatusView,
    AccessReadinessView,
    SegmentStatusView,
    PackageStatusView,
    mapper_status_view_from_raw,
    access_readiness_view_from_raw,
    segment_status_view_from_raw,
    package_status_view_from_raw,
)
from .system_actor_handle import SystemActorHandle, create_handle

__all__ = [
    "load_library",
    "bind_symbols",
    "ResultCode",
    "OperationResult",
    "ThinCAbiError",
    "raise_for_result",
    "MapperStatusView",
    "AccessReadinessView",
    "SegmentStatusView",
    "PackageStatusView",
    "mapper_status_view_from_raw",
    "access_readiness_view_from_raw",
    "segment_status_view_from_raw",
    "package_status_view_from_raw",
    "SystemActorHandle",
    "create_handle",
]

