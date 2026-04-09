using System;

using CSharpFfi.Handles;
using CSharpFfi.Native;
using CSharpFfi.Result;

namespace CSharpFfi.Enumeration
{
    /// <summary>
    /// 1. Enumeration API wrapper aligned with the Thin C ABI two-pass pattern.
    /// </summary>
    public static class EnumerationApi
    {
        public static (OperationResult Result, ulong[] Items) EnumerateMappers(SystemActorHandle handle)
        {
            handle.EnsureOpen();
            var countResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_mappers_get_count(handle.RawHandle, out var count));
            if (!countResult.Ok || count == 0UL)
            {
                return (countResult, Array.Empty<ulong>());
            }

            var buffer = new ulong[checked((int)count)];
            var inOutCount = count;
            var fillResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_mappers(handle.RawHandle, buffer, ref inOutCount));
            return (fillResult, ResizeIfNeeded(buffer, inOutCount));
        }

        public static (OperationResult Result, ulong[] Items) EnumerateSegmentors(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            var countResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_segmentors_get_count(handle.RawHandle, mapperId, out var count));
            if (!countResult.Ok || count == 0UL)
            {
                return (countResult, Array.Empty<ulong>());
            }

            var buffer = new ulong[checked((int)count)];
            var inOutCount = count;
            var fillResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_segmentors(handle.RawHandle, mapperId, buffer, ref inOutCount));
            return (fillResult, ResizeIfNeeded(buffer, inOutCount));
        }

        public static (OperationResult Result, ulong[] Items) EnumeratePackages(SystemActorHandle handle, ulong mapperId, ulong segmentorId)
        {
            handle.EnsureOpen();
            var countResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_packages_get_count(handle.RawHandle, mapperId, segmentorId, out var count));
            if (!countResult.Ok || count == 0UL)
            {
                return (countResult, Array.Empty<ulong>());
            }

            var buffer = new ulong[checked((int)count)];
            var inOutCount = count;
            var fillResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_packages(handle.RawHandle, mapperId, segmentorId, buffer, ref inOutCount));
            return (fillResult, ResizeIfNeeded(buffer, inOutCount));
        }

        public static (OperationResult Result, ulong[] Items) EnumerateSegments(SystemActorHandle handle, ulong mapperId, ulong segmentorId)
        {
            handle.EnsureOpen();
            var countResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_segments_get_count(handle.RawHandle, mapperId, segmentorId, out var count));
            if (!countResult.Ok || count == 0UL)
            {
                return (countResult, Array.Empty<ulong>());
            }

            var buffer = new ulong[checked((int)count)];
            var inOutCount = count;
            var fillResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_segments(handle.RawHandle, mapperId, segmentorId, buffer, ref inOutCount));
            return (fillResult, ResizeIfNeeded(buffer, inOutCount));
        }

        public static (OperationResult Result, ulong[] Items) EnumeratePackageSegments(SystemActorHandle handle, ulong mapperId, ulong segmentorId, ulong packageId)
        {
            handle.EnsureOpen();
            var countResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_package_segments_get_count(handle.RawHandle, mapperId, segmentorId, packageId, out var count));
            if (!countResult.Ok || count == 0UL)
            {
                return (countResult, Array.Empty<ulong>());
            }

            var buffer = new ulong[checked((int)count)];
            var inOutCount = count;
            var fillResult = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_enumerate_package_segments(handle.RawHandle, mapperId, segmentorId, packageId, buffer, ref inOutCount));
            return (fillResult, ResizeIfNeeded(buffer, inOutCount));
        }

        private static ulong[] ResizeIfNeeded(ulong[] buffer, ulong inOutCount)
        {
            if (inOutCount == (ulong)buffer.LongLength)
            {
                return buffer;
            }

            Array.Resize(ref buffer, checked((int)inOutCount));
            return buffer;
        }
    }
}
