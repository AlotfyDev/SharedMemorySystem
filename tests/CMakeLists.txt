cmake_minimum_required(VERSION 3.20)

# Stable root (parent of tests/).
set(SHM_STABLE_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")

# Local/offline GoogleTest (no internet).
set(SHM_GTEST_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/../../Dependencies/googletest/googletest-1.14.0")
if (NOT EXISTS "${SHM_GTEST_SRC_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "Local GoogleTest source not found at: ${SHM_GTEST_SRC_DIR}")
endif()

# Keep gtest from overriding parent CRT flags on Windows.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

add_subdirectory("${SHM_GTEST_SRC_DIR}" "${CMAKE_BINARY_DIR}/_deps/googletest")

add_subdirectory(gtest)
add_subdirectory(abi_hardening)
add_subdirectory(ffi)
add_subdirectory(perf)
add_subdirectory(durability)

# Fuzzing is built in a separate clang-cl configured build by default.
if (SHM_ENABLE_FUZZING)
  add_subdirectory(abi_fuzz)
endif()
