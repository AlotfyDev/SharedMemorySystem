from __future__ import annotations
from dataclasses import dataclass
import ctypes

from .result import OperationResult, ResultCode



def _result_from_raw(raw) -> OperationResult:
    return OperationResult(ResultCode(int(raw.code)))


@dataclass
class SystemActorHandle:
    lib: ctypes.CDLL
    raw_handle: ctypes.c_void_p

    @classmethod
    def create(cls, lib: ctypes.CDLL) -> tuple[OperationResult, "SystemActorHandle"]:
        raw_handle = ctypes.c_void_p()
        result = _result_from_raw(lib.thin_c_abi_create_system_actor_handle(ctypes.byref(raw_handle)))
        return result, cls(lib=lib, raw_handle=raw_handle)

    # Docs-level alias: create_handle(...)
    @classmethod
    def create_handle(cls, lib: ctypes.CDLL) -> tuple[OperationResult, "SystemActorHandle"]:
        return cls.create(lib)

    def is_valid(self) -> bool:
        return bool(self.raw_handle and self.raw_handle.value)

    def close(self) -> OperationResult:
        if not self.is_valid():
            return OperationResult(ResultCode.INVALID_STATE)
        result = _result_from_raw(self.lib.thin_c_abi_destroy_system_actor_handle(self.raw_handle))
        if result.ok:
            self.raw_handle = ctypes.c_void_p()
        return result

    def __enter__(self) -> "SystemActorHandle":
        return self

    def __exit__(self, exc_type, exc, tb) -> bool:
        self.close()
        return False


def create_handle(lib: ctypes.CDLL) -> tuple[OperationResult, SystemActorHandle]:
    return SystemActorHandle.create(lib)

