cmake_minimum_required(VERSION 3.20)

set(SHM_FFI_OUT_DIR "${SHM_STABLE_ROOT}/tests/ffi/certification_output")

# Python runner uses `python -m bindings.python_ffi.verify_runtime` and requires the repo root on PYTHONPATH.
find_package(Python3 COMPONENTS Interpreter REQUIRED)

add_test(
  NAME FFI_PY_E2E_001
  COMMAND "${Python3_EXECUTABLE}" -m bindings.python_ffi.verify_runtime
    --dll "${SHM_STABLE_ROOT}/artifacts/bin/thin_c_abi.dll"
    --outdir "${SHM_FFI_OUT_DIR}"
)

set_tests_properties(FFI_PY_E2E_001 PROPERTIES
  ENVIRONMENT "PYTHONPATH=${SHM_STABLE_ROOT}"
)

# C# runtime runner exercises the same Thin ABI + actor path via DllImport resolver.
#
# Note: We run via `dotnet run` for deterministic behavior (no reliance on committed bin/obj outputs).
add_test(
  NAME FFI_CS_E2E_001
  COMMAND dotnet run --project "${SHM_STABLE_ROOT}/bindings/csharp_ffi/RuntimeRunner/RuntimeRunner.csproj"
    --
    --dll "${SHM_STABLE_ROOT}/artifacts/bin/thin_c_abi.dll"
    --out "${SHM_FFI_OUT_DIR}"
)

