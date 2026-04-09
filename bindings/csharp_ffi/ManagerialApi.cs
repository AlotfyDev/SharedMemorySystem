using CSharpFfi.Handles;
using CSharpFfi.Native;
using CSharpFfi.Result;

namespace CSharpFfi.Managerial
{
    /// <summary>
    /// 1. Managerial API wrapper over Thin C ABI exports.
    /// </summary>
    public static class ManagerialApi
    {
        public static (OperationResult Result, ulong SegmentorId) CreateSegmentor(SystemActorHandle handle, ulong mapperId, ulong baseOffset, ulong capacity)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_create_segmentor(handle.RawHandle, mapperId, baseOffset, capacity, out var segmentorId);
            return (NativeAdapters.ToOperationResult(nativeResult), segmentorId);
        }

        public static OperationResult DeleteSegmentor(SystemActorHandle handle, ulong mapperId, ulong segmentorId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_segmentor(handle.RawHandle, mapperId, segmentorId));
        }

        public static (OperationResult Result, ulong PackageId) CreatePackage(SystemActorHandle handle, ulong mapperId, ulong segmentorId)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_create_package(handle.RawHandle, mapperId, segmentorId, out var packageId);
            return (NativeAdapters.ToOperationResult(nativeResult), packageId);
        }

        public static OperationResult DeletePackage(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_package(handle.RawHandle, mapperId, segmentorId, packageId));
        }

        public static (OperationResult Result, ulong SegmentId) AllocateSegment(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong size)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_allocate_segment(handle.RawHandle, mapperId, segmentorId, size, out var segmentId);
            return (NativeAdapters.ToOperationResult(nativeResult), segmentId);
        }

        public static OperationResult FreeSegment(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong segmentId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_free_segment(handle.RawHandle, mapperId, segmentorId, segmentId));
        }

        public static OperationResult AttachSegment(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong segmentId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_attach_segment(handle.RawHandle, mapperId, segmentorId, packageId, segmentId));
        }

        public static OperationResult DetachSegment(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong segmentId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_detach_segment(handle.RawHandle, mapperId, segmentorId, packageId, segmentId));
        }
    }
}
