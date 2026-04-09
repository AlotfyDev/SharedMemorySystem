namespace CSharpFfi.Types
{
    /// <summary>
    /// 1. Managed view/value projections.
    /// 1.1. Map directly to the current ABI POD shapes.
    /// </summary>
    public readonly record struct MapperStatusView(
        ulong Id,
        uint State,
        bool Available,
        bool DeletionReady,
        uint BackingMode);

    public readonly record struct AccessReadinessView(
        ulong Mapper,
        bool MapperAvailable,
        bool BackingReady,
        bool OwnerModelSingleWriter,
        bool SerializedMutationRequired);

    public readonly record struct SegmentStatusView(
        ulong Id,
        ulong Offset,
        ulong Size,
        uint State,
        bool Attached);

    public readonly record struct PackageStatusView(
        ulong Id,
        bool Empty,
        ulong MembershipCount);
}
