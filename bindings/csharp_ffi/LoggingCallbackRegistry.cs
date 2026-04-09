using System;

namespace SharedMemorySystem;

public sealed class LoggingCallbackRegistry
{
    public ErrorLogSink? ErrorSink { get; private set; }
    public WarningLogSink? WarningSink { get; private set; }
    public InfoLogSink? InfoSink { get; private set; }
    public DebugLogSink? DebugSink { get; private set; }

    public ErrorLogSink BindError(Action<LogRecord> sink) { ErrorSink = (ref LogRecordRaw raw, IntPtr _) => sink(ExtensionAdaptation.Adapt(raw)); return ErrorSink; }
    public WarningLogSink BindWarning(Action<LogRecord> sink) { WarningSink = (ref LogRecordRaw raw, IntPtr _) => sink(ExtensionAdaptation.Adapt(raw)); return WarningSink; }
    public InfoLogSink BindInfo(Action<LogRecord> sink) { InfoSink = (ref LogRecordRaw raw, IntPtr _) => sink(ExtensionAdaptation.Adapt(raw)); return InfoSink; }
    public DebugLogSink BindDebug(Action<LogRecord> sink) { DebugSink = (ref LogRecordRaw raw, IntPtr _) => sink(ExtensionAdaptation.Adapt(raw)); return DebugSink; }
}