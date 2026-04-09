"""1. Result module.
1.1. Projects ABI result codes into Python-friendly values and helpers.
"""

from __future__ import annotations

from dataclasses import dataclass
from enum import IntEnum


class ResultCode(IntEnum):
    """2. Symbolic result codes aligned with the Thin C ABI contract."""

    OK = 0
    NOT_FOUND = 1
    ALREADY_EXISTS = 2
    INVALID_ARGUMENT = 3
    INVALID_STATE = 4
    INSUFFICIENT_SPACE = 5
    BLOCKED_BY_CHILDREN = 6
    MAPPER_UNAVAILABLE = 7
    BACKING_UNAVAILABLE = 8
    ACCESS_NOT_READY = 9
    PATH_INVALID = 10
    IO_FAILURE = 11
    PERSISTENCE_UNAVAILABLE = 12
    DUPLICATE_MEMBERSHIP = 13
    ATTACHED_SEGMENT = 14
    NOT_IMPLEMENTED = 15
    REENTRANCY_VIOLATION = 16


@dataclass(frozen=True)
class OperationResult:
    """3. Explicit Python-side operation result projection."""

    code: ResultCode

    @property
    def ok(self) -> bool:
        return self.code == ResultCode.OK


class ThinCAbiError(RuntimeError):
    """4. Base Python exception mapped from ABI failures."""

    def __init__(self, result: OperationResult) -> None:
        self.result = result
        super().__init__(f"Thin C ABI failure: {result.code.name}")


def raise_for_result(result: OperationResult) -> None:
    """5. Raise mapped base exception when result is not OK."""
    if not result.ok:
        raise ThinCAbiError(result)
