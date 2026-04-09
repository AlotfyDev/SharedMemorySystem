using System.Runtime.InteropServices;

namespace CSharpFfi.Native
{
    /// <summary>
    /// 1. Raw interop structures.
    /// 1.1. Mirror ABI POD shapes explicitly.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeResultStruct
    {
        public uint Code;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeMapperStatusViewStruct
    {
        public ulong Id;
        public uint State;
        public uint Available;
        public uint DeletionReady;
        public uint BackingMode;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeAccessReadinessViewStruct
    {
        public ulong Mapper;
        public uint MapperAvailable;
        public uint BackingReady;
        public uint OwnerModelSingleWriter;
        public uint SerializedMutationRequired;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeSegmentStatusViewStruct
    {
        public ulong Id;
        public ulong Offset;
        public ulong Size;
        public uint State;
        public uint Attached;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativePackageStatusViewStruct
    {
        public ulong Id;
        public uint Empty;
        public ulong MembershipCount;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Ansi)]
    internal unsafe struct NativeLogRecordStruct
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

        // Fixed buffer matches `char message[256]` in the Thin ABI logging contract header.
        public fixed byte Message[256];
    }
}
