namespace CSharpFfi.Result
{
    /// <summary>
    /// 1. Managed result code projection.
    /// 1.1. Aligned to the current Thin C ABI numeric contract.
    /// </summary>
    public enum ResultCode : uint
    {
        Ok = 0,
        NotFound = 1,
        AlreadyExists = 2,
        InvalidArgument = 3,
        InvalidState = 4,
        InsufficientSpace = 5,
        BlockedByChildren = 6,
        MapperUnavailable = 7,
        BackingUnavailable = 8,
        AccessNotReady = 9,
        PathInvalid = 10,
        IoFailure = 11,
        PersistenceUnavailable = 12,
        DuplicateMembership = 13,
        AttachedSegment = 14,
        NotImplemented = 15,
        ReentrancyViolation = 16
    }
}
