cmake_minimum_required(VERSION 3.20)
project(SharedMemorySystemStable LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(SHM_ENABLE_TESTING "Build SharedMemorySystem test targets" ON)
option(SHM_BUILD_THIN_C_ABI "Build Thin C ABI shared library (thin_c_abi.dll)" ON)
option(SHM_WARNINGS_AS_ERRORS "Treat project warnings as errors (does not affect third-party deps)" OFF)
option(SHM_ENABLE_FUZZING "Enable fuzzing targets (clang-cl/libFuzzer on Windows)" OFF)

set(SHM_STABLE_ROOT "${CMAKE_CURRENT_LIST_DIR}")

add_library(shm_warnings INTERFACE)
if (SHM_WARNINGS_AS_ERRORS)
  if (MSVC)
    target_compile_options(shm_warnings INTERFACE /W4 /WX)
  else()
    target_compile_options(shm_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)
  endif()
endif()

if (SHM_BUILD_THIN_C_ABI)
  add_library(thin_c_abi SHARED
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_handles.cpp"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_administrative.cpp"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_managerial.cpp"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_query.cpp"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_enumeration.cpp"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_composed.cpp"
  )

  target_include_directories(thin_c_abi PRIVATE
    "${SHM_STABLE_ROOT}/src"
    "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
    "${SHM_STABLE_ROOT}/src/domain/supporting_types"
    "${SHM_STABLE_ROOT}/src/domain/file_mapper"
    "${SHM_STABLE_ROOT}/src/domain/segmentor"
    "${SHM_STABLE_ROOT}/src/orchestration/system_actor"
    "${SHM_STABLE_ROOT}/src/orchestration/system_actor/Actor_Result"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/include"
    "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src"
  )

  target_compile_definitions(thin_c_abi PRIVATE
    THIN_C_ABI_BUILDING_DLL
  )

  target_link_libraries(thin_c_abi PRIVATE shm_warnings)

  set_target_properties(thin_c_abi PROPERTIES
    OUTPUT_NAME "thin_c_abi"
    PREFIX ""
  )

  add_custom_command(TARGET thin_c_abi POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SHM_STABLE_ROOT}/artifacts/bin"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:thin_c_abi>" "${SHM_STABLE_ROOT}/artifacts/bin/"
    VERBATIM
  )

  # When using MSYS2/MinGW, the produced DLL depends on runtime DLLs that must be
  # discoverable at execution time (ctest, python ctypes, csharp DllImport).
  if (CMAKE_CXX_COMPILER MATCHES "msys64.*/mingw64")
    get_filename_component(SHM_MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(dep IN ITEMS libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
      if (EXISTS "${SHM_MINGW_BIN_DIR}/${dep}")
        add_custom_command(TARGET thin_c_abi POST_BUILD
          COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SHM_MINGW_BIN_DIR}/${dep}" "${SHM_STABLE_ROOT}/artifacts/bin/"
          VERBATIM
        )
      endif()
    endforeach()
  endif()
endif()

if (SHM_ENABLE_TESTING)
  enable_testing()
  add_subdirectory(tests)
endif()
