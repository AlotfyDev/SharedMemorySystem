using System;
using System.Runtime.InteropServices;

namespace SharedMemorySystem;

public enum ExtensionResultCode : uint
{
    Ok = 0, NotFound = 1, AlreadyExists = 2, InvalidArgument = 3, InvalidState = 4,
    InsufficientSpace = 5, BlockedByChildren = 6, MapperUnavailable = 7, BackingUnavailable = 8,
    AccessNotReady = 9, PathInvalid = 10, IoFailure = 11, PersistenceUnavailable = 12,
    DuplicateMembership = 13, AttachedSegment = 14, NotImplemented = 15
}

public enum LogCategory : uint
{
    Lifecycle = 1, Allocation = 2, Membership = 3, Readiness = 4, FileBacking = 5,
    Query = 6, Administrative = 7, Managerial = 8, Composed = 9, Interop = 10
}

public enum LogEventCode : uint
{
    MapperCreated = 1, MapperOpened = 2, MapperOpenFailed = 3, MapperClosed = 4, SegmentorCreated = 5,
    PackageCreated = 6, SegmentAllocationSucceeded = 7, SegmentAllocationFailedInsufficientSpace = 8,
    SegmentAttachSucceeded = 9, SegmentAttachFailedDuplicateMembership = 10, SegmentDetachSucceeded = 11,
    SegmentDetachFailedNotFound = 12, FileBackingOpenSucceeded = 13, FileBackingOpenFailed = 14,
    FileBackingFlushSucceeded = 15, FileBackingFlushFailed = 16, ReadinessBecameReady = 17,
    ReadinessBecameUnavailable = 18
}

[StructLayout(LayoutKind.Sequential)]
public struct ThinCAbiResult { public uint Code; }

[StructLayout(LayoutKind.Sequential)]
public struct AccessReadinessViewRaw
{
    public ulong Mapper;
    public uint MapperAvailable;
    public uint BackingReady;
    public uint OwnerModelSingleWriter;
    public uint SerializedMutationRequired;
}

[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
public struct LogRecordRaw
{
    public uint Version;
    public uint Category;
    public uint EventCode;
    public ulong TimestampUs;
    public ulong OriginId;
    public ulong MapperId;
    public ulong SegmentorId;
    public ulong PackageId;
    public ulong SegmentId;
    public long Value0;
    public long Value1;
    public long Value2;
    public long Value3;
    [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 256)]
    public string Message;
}

[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate void ErrorLogSink(ref LogRecordRaw record, IntPtr userData);
[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate void WarningLogSink(ref LogRecordRaw record, IntPtr userData);
[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate void InfoLogSink(ref LogRecordRaw record, IntPtr userData);
[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
public delegate void DebugLogSink(ref LogRecordRaw record, IntPtr userData);

public static class ExtensionNative
{
    [DllImport("thin_c_abi", CallingConvention = CallingConvention.Cdecl)]
    public static extern ThinCAbiResult thin_c_abi_register_error_logger(IntPtr handle, ErrorLogSink sink, IntPtr userData);
    [DllImport("thin_c_abi", CallingConvention = CallingConvention.Cdecl)]
    public static extern ThinCAbiResult thin_c_abi_register_warning_logger(IntPtr handle, WarningLogSink sink, IntPtr userData);
    [DllImport("thin_c_abi", CallingConvention = CallingConvention.Cdecl)]
    public static extern ThinCAbiResult thin_c_abi_register_info_logger(IntPtr handle, InfoLogSink sink, IntPtr userData);
    [DllImport("thin_c_abi", CallingConvention = CallingConvention.Cdecl)]
    public static extern ThinCAbiResult thin_c_abi_register_debug_logger(IntPtr handle, DebugLogSink sink, IntPtr userData);
    [DllImport("thin_c_abi", CallingConvention = CallingConvention.Cdecl)]
    public static extern ThinCAbiResult thin_c_abi_query_mapper_access_readiness(IntPtr handle, ulong mapperId, out AccessReadinessViewRaw view);
}