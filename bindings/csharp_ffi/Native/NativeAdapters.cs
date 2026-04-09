using CSharpFfi.Result;
using CSharpFfi.Types;

namespace CSharpFfi.Native
{
    internal static class NativeAdapters
    {
        internal static OperationResult ToOperationResult(NativeResultStruct raw)
            => new((ResultCode)raw.Code);

        internal static MapperStatusView ToView(NativeMapperStatusViewStruct raw)
            => new(raw.Id, raw.State, raw.Available != 0U, raw.DeletionReady != 0U, raw.BackingMode);

        internal static AccessReadinessView ToView(NativeAccessReadinessViewStruct raw)
            => new(raw.Mapper, raw.MapperAvailable != 0U, raw.BackingReady != 0U, raw.OwnerModelSingleWriter != 0U, raw.SerializedMutationRequired != 0U);

        internal static SegmentStatusView ToView(NativeSegmentStatusViewStruct raw)
            => new(raw.Id, raw.Offset, raw.Size, raw.State, raw.Attached != 0U);

        internal static PackageStatusView ToView(NativePackageStatusViewStruct raw)
            => new(raw.Id, raw.Empty != 0U, raw.MembershipCount);
    }
}
