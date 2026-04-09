cmake_minimum_required(VERSION 3.20)

set(SHM_PERF_OUT_DIR "${SHM_STABLE_ROOT}/tests/perf/certification_output")
set(SHM_PERF_THRESHOLDS_CSV "${SHM_STABLE_ROOT}/tests/perf/Perf_Thresholds.csv" CACHE STRING "Perf thresholds CSV path (empty disables gating)")

add_executable(bench_core_ops
  bench_core_ops.cpp
)

target_include_directories(bench_core_ops PRIVATE
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/include"
)

target_link_libraries(bench_core_ops PRIVATE
  thin_c_abi
  shm_warnings
)

# Ensure bench executable can run under CTest by placing the Thin ABI DLL and its
# runtime deps next to the executable.
add_custom_command(TARGET bench_core_ops POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:thin_c_abi>" "$<TARGET_FILE_DIR:bench_core_ops>/"
  VERBATIM
)

if (CMAKE_CXX_COMPILER MATCHES "msys64.*/mingw64")
  get_filename_component(SHM_MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
  foreach(dep IN ITEMS libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
    if (EXISTS "${SHM_MINGW_BIN_DIR}/${dep}")
      add_custom_command(TARGET bench_core_ops POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SHM_MINGW_BIN_DIR}/${dep}" "$<TARGET_FILE_DIR:bench_core_ops>/"
        VERBATIM
      )
    endif()
  endforeach()
endif()

add_executable(stress_mem_runner
  stress_mem_runner.cpp
)

target_include_directories(stress_mem_runner PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
)

target_link_libraries(stress_mem_runner PRIVATE
  shm_warnings
)

set(_bench_cmd bench_core_ops
  --out "${SHM_PERF_OUT_DIR}/Perf_Summary.csv"
  --iters 2000
)
if (NOT "${SHM_PERF_THRESHOLDS_CSV}" STREQUAL "")
  list(APPEND _bench_cmd --thresholds "${SHM_PERF_THRESHOLDS_CSV}")
endif()

add_test(
  NAME PERF_CORE_001
  COMMAND ${_bench_cmd}
)

add_test(
  NAME STRESS_MEM_001
  COMMAND stress_mem_runner
    --out "${SHM_PERF_OUT_DIR}/StressMem_Summary.csv"
    --seed 1
    --steps 20000
)
