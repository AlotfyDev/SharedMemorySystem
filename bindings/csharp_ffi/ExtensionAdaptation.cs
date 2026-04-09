namespace SharedMemorySystem;

public readonly record struct AccessReadinessView(
    ulong Mapper,
    uint MapperAvailable,
    uint BackingReady,
    uint OwnerModelSingleWriter,
    uint SerializedMutationRequired);

public readonly record struct LogRecord(
    uint Version,
    uint Category,
    uint EventCode,
    ulong TimestampUs,
    ulong OriginId,
    ulong MapperId,
    ulong SegmentorId,
    ulong PackageId,
    ulong SegmentId,
    long Value0,
    long Value1,
    long Value2,
    long Value3,
    string Message);

public static class ExtensionAdaptation
{
    public static AccessReadinessView Adapt(AccessReadinessViewRaw raw)
        => new(raw.Mapper, raw.MapperAvailable, raw.BackingReady, raw.OwnerModelSingleWriter, raw.SerializedMutationRequired);

    public static LogRecord Adapt(LogRecordRaw raw)
        => new(raw.Version, raw.Category, raw.EventCode, raw.TimestampUs, raw.OriginId, raw.MapperId, raw.SegmentorId, raw.PackageId, raw.SegmentId, raw.Value0, raw.Value1, raw.Value2, raw.Value3, raw.Message ?? string.Empty);
}