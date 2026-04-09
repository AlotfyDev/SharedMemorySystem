using CSharpFfi.Handles;
using CSharpFfi.Native;
using CSharpFfi.Result;

namespace CSharpFfi.Composed
{
    /// <summary>
    /// 1. Composed API wrapper over Thin C ABI exports.
    /// </summary>
    public static class ComposedApi
    {
        public static (OperationResult Result, ulong MapperId) CreateAndOpenMapper(SystemActorHandle handle)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_create_and_open_mapper(handle.RawHandle, out var mapperId);
            return (NativeAdapters.ToOperationResult(nativeResult), mapperId);
        }

        public static (OperationResult Result, ulong SegmentorId, ulong PackageId) CreateSegmentorAndPackage(SystemActorHandle handle, ulong mapperId, ulong baseOffset, ulong capacity)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_create_segmentor_and_package(handle.RawHandle, mapperId, baseOffset, capacity, out var segmentorId, out var packageId);
            return (NativeAdapters.ToOperationResult(nativeResult), segmentorId, packageId);
        }

        public static (OperationResult Result, ulong SegmentId) AllocateSegmentAndAttach(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong size)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_allocate_segment_and_attach(handle.RawHandle, mapperId, segmentorId, packageId, size, out var segmentId);
            return (NativeAdapters.ToOperationResult(nativeResult), segmentId);
        }

        public static OperationResult DetachSegmentAndFree(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong segmentId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_detach_segment_and_free(handle.RawHandle, mapperId, segmentorId, packageId, segmentId));
        }
    }
}
