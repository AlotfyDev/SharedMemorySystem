from __future__ import annotations
from dataclasses import dataclass
from .logging_types import LogRecord


@dataclass(frozen=True)
class AccessReadinessView:
    mapper: int
    mapper_available: int
    backing_ready: int
    owner_model_single_writer: int
    serialized_mutation_required: int



def adapt_log_record(raw) -> LogRecord:
    msg = bytes(raw.message).split(b"\x00", 1)[0].decode("utf-8", errors="replace")
    return LogRecord(
        version=int(raw.version),
        category=int(raw.category),
        event_code=int(raw.event_code),
        timestamp_us=int(raw.timestamp_us),
        origin_id=int(raw.origin_id),
        mapper_id=int(raw.mapper_id),
        segmentor_id=int(raw.segmentor_id),
        package_id=int(raw.package_id),
        segment_id=int(raw.segment_id),
        value0=int(raw.value0),
        value1=int(raw.value1),
        value2=int(raw.value2),
        value3=int(raw.value3),
        message=msg,
    )



def adapt_access_readiness(raw) -> AccessReadinessView:
    return AccessReadinessView(
        mapper=int(raw.mapper),
        mapper_available=int(raw.mapper_available),
        backing_ready=int(raw.backing_ready),
        owner_model_single_writer=int(raw.owner_model_single_writer),
        serialized_mutation_required=int(raw.serialized_mutation_required),
    )

