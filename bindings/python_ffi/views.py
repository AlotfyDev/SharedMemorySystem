from __future__ import annotations
from dataclasses import dataclass
from .abi_structs import (
    MapperStatusViewStruct,
    AccessReadinessViewStruct,
    SegmentStatusViewStruct,
    PackageStatusViewStruct,
)


@dataclass(frozen=True)
class MapperStatusView:
    id: int
    state: int
    available: int
    deletion_ready: int
    backing_mode: int = 0


@dataclass(frozen=True)
class AccessReadinessView:
    mapper: int
    mapper_available: int
    backing_ready: int
    owner_model_single_writer: int
    serialized_mutation_required: int


@dataclass(frozen=True)
class SegmentStatusView:
    id: int
    offset: int
    size: int
    state: int
    attached: int


@dataclass(frozen=True)
class PackageStatusView:
    id: int
    empty: int
    membership_count: int


def mapper_status_view_from_raw(raw: MapperStatusViewStruct) -> MapperStatusView:
    return MapperStatusView(int(raw.id), int(raw.state), int(raw.available), int(raw.deletion_ready), int(raw.backing_mode))


def access_readiness_view_from_raw(raw: AccessReadinessViewStruct) -> AccessReadinessView:
    return AccessReadinessView(
        int(raw.mapper),
        int(raw.mapper_available),
        int(raw.backing_ready),
        int(raw.owner_model_single_writer),
        int(raw.serialized_mutation_required),
    )


def segment_status_view_from_raw(raw: SegmentStatusViewStruct) -> SegmentStatusView:
    return SegmentStatusView(int(raw.id), int(raw.offset), int(raw.size), int(raw.state), int(raw.attached))


def package_status_view_from_raw(raw: PackageStatusViewStruct) -> PackageStatusView:
    return PackageStatusView(int(raw.id), int(raw.empty), int(raw.membership_count))
