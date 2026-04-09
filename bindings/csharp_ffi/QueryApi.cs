using CSharpFfi.Handles;
using CSharpFfi.Native;
using CSharpFfi.Result;
using CSharpFfi.Types;

namespace CSharpFfi.Query
{
    /// <summary>
    /// 1. Query API wrapper over Thin C ABI exports.
    /// </summary>
    public static class QueryApi
    {
        public static (OperationResult Result, MapperStatusView View) QueryMapperState(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_query_mapper_state(handle.RawHandle, mapperId, out var rawView);
            return (NativeAdapters.ToOperationResult(nativeResult), NativeAdapters.ToView(rawView));
        }

        public static (OperationResult Result, bool Available) QueryMapperAvailability(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_query_mapper_availability(handle.RawHandle, mapperId, out var available);
            return (NativeAdapters.ToOperationResult(nativeResult), available != 0U);
        }

        public static (OperationResult Result, AccessReadinessView View) QueryMapperAccessReadiness(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_query_mapper_access_readiness(handle.RawHandle, mapperId, out var rawView);
            return (NativeAdapters.ToOperationResult(nativeResult), NativeAdapters.ToView(rawView));
        }

        public static (OperationResult Result, SegmentStatusView View) QuerySegmentById(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong segmentId)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_query_segment_by_id(handle.RawHandle, mapperId, segmentorId, segmentId, out var rawView);
            return (NativeAdapters.ToOperationResult(nativeResult), NativeAdapters.ToView(rawView));
        }

        public static (OperationResult Result, SegmentStatusView View) QuerySegmentByOffset(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong offset)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_query_segment_by_offset(handle.RawHandle, mapperId, segmentorId, offset, out var rawView);
            return (NativeAdapters.ToOperationResult(nativeResult), NativeAdapters.ToView(rawView));
        }

        public static (OperationResult Result, PackageStatusView View) QueryPackage(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_query_package(handle.RawHandle, mapperId, segmentorId, packageId, out var rawView);
            return (NativeAdapters.ToOperationResult(nativeResult), NativeAdapters.ToView(rawView));
        }
    }
}
