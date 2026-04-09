cmake_minimum_required(VERSION 3.20)

# This directory is only added when SHM_ENABLE_FUZZING=ON.
# It is intended to be built with clang-cl on Windows (MSVC target) so libFuzzer works.

set(SHM_FUZZ_OUT_DIR "${SHM_STABLE_ROOT}/tests/abi_hardening/certification_output")

add_executable(shm_fuzz_thin_c_abi
  thin_c_abi_fuzz_target.cpp
)

target_include_directories(shm_fuzz_thin_c_abi PRIVATE
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/include"
)

target_link_libraries(shm_fuzz_thin_c_abi PRIVATE
  thin_c_abi
)

if (WIN32)
  # Required by sanitizer runtime symbolization on Windows.
  target_link_libraries(shm_fuzz_thin_c_abi PRIVATE
    shell32
    dbghelp
  )
endif()

# Sanitizer/Fuzzer flags. These are expected to be supported when building with clang-cl.
# Notes:
# - On Windows, clang-cl + ASan instrumentation typically requires MSVC's `stl_asan.lib`.
#   If it's not present in the machine toolset, fuzz builds will fail to link.
# - We still want a working coverage-guided libFuzzer campaign even when ASan STL is unavailable.
#   So we enable libFuzzer instrumentation and link the ASan *runtime* libs manually to satisfy
#   sanitizer runtime symbol deps (e.g. __coe_win::*), without relying on MSVC's ASan STL.
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  # Compile-time instrumentation flags (clang-cl). Do NOT pass these to lld-link directly.
  target_compile_options(shm_fuzz_thin_c_abi PRIVATE
    -fsanitize=fuzzer,address
  )
endif()

# Runtime deps:
# - thin_c_abi.dll next to the fuzzer exe
add_custom_command(TARGET shm_fuzz_thin_c_abi POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:thin_c_abi>" "$<TARGET_FILE_DIR:shm_fuzz_thin_c_abi>/"
  VERBATIM
)

# - ASan dynamic runtime next to the fuzzer exe (so it runs from a clean env)
# Note: On Windows with MSVC-style generators, CMake invokes lld-link directly.
# We therefore link required runtime libraries explicitly.
set(SHM_VS_MSCV_LIB_DIR "" CACHE PATH "MSVC lib/x64 dir containing clang_rt.fuzzer_* and clang_rt.asan_* and stl_asan.lib")
set(SHM_VS_ASAN_DLL_PATH "" CACHE FILEPATH "Path to clang_rt.asan_dynamic-x86_64.dll for staging next to fuzz exe")

if (WIN32 AND NOT "${SHM_VS_MSCV_LIB_DIR}" STREQUAL "")
  # Prefer VS-provided fuzzer libs to avoid /failifmismatch runtime directives.
  target_link_libraries(shm_fuzz_thin_c_abi PRIVATE
    "${SHM_VS_MSCV_LIB_DIR}/clang_rt.fuzzer_MD-x86_64.lib"
    "${SHM_VS_MSCV_LIB_DIR}/clang_rt.asan_dynamic_runtime_thunk-x86_64.lib"
    "${SHM_VS_MSCV_LIB_DIR}/clang_rt.asan_dynamic-x86_64.lib"
    "${SHM_VS_MSCV_LIB_DIR}/stl_asan.lib"
  )
endif()

if (WIN32 AND NOT "${SHM_VS_ASAN_DLL_PATH}" STREQUAL "")
  add_custom_command(TARGET shm_fuzz_thin_c_abi POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${SHM_VS_ASAN_DLL_PATH}"
      "$<TARGET_FILE_DIR:shm_fuzz_thin_c_abi>/clang_rt.asan_dynamic-x86_64.dll"
    VERBATIM
  )
endif()

# Smoke gate (very short): ensures the fuzzer binary runs and can execute a bounded run without crashing.
add_test(
  NAME ABI_FUZZ_SMOKE_001
  COMMAND shm_fuzz_thin_c_abi
    -runs=200
    -max_len=256
    -print_final_stats=1
)
