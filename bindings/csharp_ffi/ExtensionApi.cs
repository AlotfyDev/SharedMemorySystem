using System;

namespace SharedMemorySystem;

public static class ExtensionApi
{
    public static uint RegisterErrorLogger(IntPtr handle, LoggingCallbackRegistry registry, Action<LogRecord> sink)
        => ExtensionNative.thin_c_abi_register_error_logger(handle, registry.BindError(sink), IntPtr.Zero).Code;

    public static uint RegisterWarningLogger(IntPtr handle, LoggingCallbackRegistry registry, Action<LogRecord> sink)
        => ExtensionNative.thin_c_abi_register_warning_logger(handle, registry.BindWarning(sink), IntPtr.Zero).Code;

    public static uint RegisterInfoLogger(IntPtr handle, LoggingCallbackRegistry registry, Action<LogRecord> sink)
        => ExtensionNative.thin_c_abi_register_info_logger(handle, registry.BindInfo(sink), IntPtr.Zero).Code;

    public static uint RegisterDebugLogger(IntPtr handle, LoggingCallbackRegistry registry, Action<LogRecord> sink)
        => ExtensionNative.thin_c_abi_register_debug_logger(handle, registry.BindDebug(sink), IntPtr.Zero).Code;

    public static (uint code, AccessReadinessView view) QueryAccessReadiness(IntPtr handle, ulong mapperId)
    {
        var result = ExtensionNative.thin_c_abi_query_mapper_access_readiness(handle, mapperId, out var raw);
        return (result.Code, ExtensionAdaptation.Adapt(raw));
    }
}