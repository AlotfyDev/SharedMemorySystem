from __future__ import annotations
import ctypes
from typing import Callable

from .abi_structs import LogRecordStruct
from .extension_adaptation import adapt_log_record


LOG_SINK_CALLBACK = ctypes.CFUNCTYPE(None, ctypes.POINTER(LogRecordStruct), ctypes.c_void_p)


class LoggingCallbackRegistry:
    def __init__(self) -> None:
        self._error_sink = None
        self._warning_sink = None
        self._info_sink = None
        self._debug_sink = None

    def _wrap(self, py_sink: Callable[[object], None]):
        def _cb(record_ptr, user_data):
            _ = user_data
            py_sink(adapt_log_record(record_ptr.contents))

        return LOG_SINK_CALLBACK(_cb)

    def bind_error(self, py_sink):
        self._error_sink = self._wrap(py_sink)
        return self._error_sink

    def bind_warning(self, py_sink):
        self._warning_sink = self._wrap(py_sink)
        return self._warning_sink

    def bind_info(self, py_sink):
        self._info_sink = self._wrap(py_sink)
        return self._info_sink

    def bind_debug(self, py_sink):
        self._debug_sink = self._wrap(py_sink)
        return self._debug_sink

