using System;
using System.Runtime.InteropServices;

namespace CSharpFfi.Native
{
    /// <summary>
    /// 1. Native import container.
    /// 1.1. Declares Thin C ABI imports using DllImport.
    /// 1.2. Maps to Expanded Matrix 1.4.1 and 1.4.3.
    /// </summary>
    internal static class NativeMethods
    {
        internal const string LibraryName = "thin_c_abi";

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_create_system_actor_handle(out IntPtr outHandle);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_destroy_system_actor_handle(IntPtr handle);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_get_system_actor_id(IntPtr handle, out ulong outActorId);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void NativeInfoLogSink(ref NativeLogRecordStruct record, IntPtr userData);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void NativeWarningLogSink(ref NativeLogRecordStruct record, IntPtr userData);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void NativeErrorLogSink(ref NativeLogRecordStruct record, IntPtr userData);

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void NativeDebugLogSink(ref NativeLogRecordStruct record, IntPtr userData);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_register_info_logger(IntPtr handle, NativeInfoLogSink sink, IntPtr userData);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_register_warning_logger(IntPtr handle, NativeWarningLogSink sink, IntPtr userData);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_register_error_logger(IntPtr handle, NativeErrorLogSink sink, IntPtr userData);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_register_debug_logger(IntPtr handle, NativeDebugLogSink sink, IntPtr userData);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_create_mapper(IntPtr handle, out ulong outMapperId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_open_mapper(IntPtr handle, ulong mapperId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_close_mapper(IntPtr handle, ulong mapperId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_delete_mapper(IntPtr handle, ulong mapperId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_configure_mapper_backing_mode(IntPtr handle, ulong mapperId, uint mode);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_create_segmentor(IntPtr handle, ulong mapperId, ulong baseOffset, ulong capacity, out ulong outSegmentorId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_delete_segmentor(IntPtr handle, ulong mapperId, ulong segmentorId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_create_package(IntPtr handle, ulong mapperId, ulong segmentorId, out ulong outPackageId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_delete_package(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_allocate_segment(IntPtr handle, ulong mapperId, ulong segmentorId, ulong size, out ulong outSegmentId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_free_segment(IntPtr handle, ulong mapperId, ulong segmentorId, ulong segmentId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_attach_segment(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong segmentId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_detach_segment(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong segmentId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_query_mapper_state(IntPtr handle, ulong mapperId, out NativeMapperStatusViewStruct outView);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_query_mapper_availability(IntPtr handle, ulong mapperId, out uint outAvailable);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_query_mapper_access_readiness(IntPtr handle, ulong mapperId, out NativeAccessReadinessViewStruct outView);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_query_segment_by_id(IntPtr handle, ulong mapperId, ulong segmentorId, ulong segmentId, out NativeSegmentStatusViewStruct outView);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_query_segment_by_offset(IntPtr handle, ulong mapperId, ulong segmentorId, ulong offset, out NativeSegmentStatusViewStruct outView);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_query_package(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, out NativePackageStatusViewStruct outView);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_mappers_get_count(IntPtr handle, out ulong outCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_segmentors_get_count(IntPtr handle, ulong mapperId, out ulong outCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_packages_get_count(IntPtr handle, ulong mapperId, ulong segmentorId, out ulong outCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_segments_get_count(IntPtr handle, ulong mapperId, ulong segmentorId, out ulong outCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_package_segments_get_count(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, out ulong outCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_mappers(IntPtr handle, [Out] ulong[] buffer, ref ulong inOutCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_segmentors(IntPtr handle, ulong mapperId, [Out] ulong[] buffer, ref ulong inOutCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_packages(IntPtr handle, ulong mapperId, ulong segmentorId, [Out] ulong[] buffer, ref ulong inOutCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_segments(IntPtr handle, ulong mapperId, ulong segmentorId, [Out] ulong[] buffer, ref ulong inOutCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_enumerate_package_segments(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, [Out] ulong[] buffer, ref ulong inOutCount);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_create_and_open_mapper(IntPtr handle, out ulong outMapperId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_create_segmentor_and_package(IntPtr handle, ulong mapperId, ulong baseOffset, ulong capacity, out ulong outSegmentorId, out ulong outPackageId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_allocate_segment_and_attach(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong size, out ulong outSegmentId);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        internal static extern NativeResultStruct thin_c_abi_detach_segment_and_free(IntPtr handle, ulong mapperId, ulong segmentorId, ulong packageId, ulong segmentId);
    }
}
