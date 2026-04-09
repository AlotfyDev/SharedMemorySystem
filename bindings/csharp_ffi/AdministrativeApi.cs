using CSharpFfi.Handles;
using CSharpFfi.Native;
using CSharpFfi.Result;

namespace CSharpFfi.Administrative
{
    /// <summary>
    /// 1. Administrative API wrapper over Thin C ABI exports.
    /// </summary>
    public static class AdministrativeApi
    {
        public static (OperationResult Result, ulong MapperId) CreateMapper(SystemActorHandle handle)
        {
            handle.EnsureOpen();
            var nativeResult = NativeMethods.thin_c_abi_create_mapper(handle.RawHandle, out var mapperId);
            return (NativeAdapters.ToOperationResult(nativeResult), mapperId);
        }

        public static OperationResult OpenMapper(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_open_mapper(handle.RawHandle, mapperId));
        }

        public static OperationResult CloseMapper(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_close_mapper(handle.RawHandle, mapperId));
        }

        public static OperationResult DeleteMapper(SystemActorHandle handle, ulong mapperId)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_mapper(handle.RawHandle, mapperId));
        }

        public static OperationResult ConfigureMapperBackingMode(SystemActorHandle handle, ulong mapperId, uint mode)
        {
            handle.EnsureOpen();
            return NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_configure_mapper_backing_mode(handle.RawHandle, mapperId, mode));
        }
    }
}
