using System;

using CSharpFfi.Native;
using CSharpFfi.Result;

namespace CSharpFfi.Handles
{
    /// <summary>
    /// 1. Top-level managed wrapper over the Thin C ABI actor handle.
    /// </summary>
    public sealed class SystemActorHandle : IDisposable
    {
        public IntPtr RawHandle { get; private set; }
        public bool IsClosed { get; private set; }

        public SystemActorHandle(IntPtr rawHandle)
        {
            RawHandle = rawHandle;
        }

        public static (OperationResult Result, SystemActorHandle? Handle) Create()
        {
            var nativeResult = NativeMethods.thin_c_abi_create_system_actor_handle(out var rawHandle);
            var result = NativeAdapters.ToOperationResult(nativeResult);
            return (result, result.Ok ? new SystemActorHandle(rawHandle) : null);
        }

        public OperationResult Close()
        {
            if (IsClosed)
            {
                return new OperationResult(ResultCode.InvalidState);
            }

            var result = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_destroy_system_actor_handle(RawHandle));
            if (result.Ok)
            {
                IsClosed = true;
                RawHandle = IntPtr.Zero;
            }
            return result;
        }

        public void Dispose()
        {
            if (!IsClosed)
            {
                _ = Close();
            }
            GC.SuppressFinalize(this);
        }

        internal void EnsureOpen()
        {
            if (IsClosed || RawHandle == IntPtr.Zero)
            {
                throw new InvalidOperationException("SystemActorHandle is closed.");
            }
        }
    }
}
