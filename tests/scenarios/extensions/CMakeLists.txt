cmake_minimum_required(VERSION 3.20)
project(SharedMemoryExtensionsScenarios LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(STABLE_ROOT ${CMAKE_CURRENT_LIST_DIR}/../../..)
set(ABI_ROOT ${STABLE_ROOT}/src/interop/thin_c_abi)

add_executable(shared_memory_extensions_scenarios
    extensions_scenarios_runner.cpp
    ${ABI_ROOT}/src/thin_c_abi_administrative.cpp
    ${ABI_ROOT}/src/thin_c_abi_managerial.cpp
    ${ABI_ROOT}/src/thin_c_abi_query.cpp
    ${ABI_ROOT}/src/thin_c_abi_enumeration.cpp
    ${ABI_ROOT}/src/thin_c_abi_composed.cpp
    ${ABI_ROOT}/src/thin_c_abi_handles.cpp
)

target_include_directories(shared_memory_extensions_scenarios PRIVATE
    ${ABI_ROOT}/include
    ${ABI_ROOT}/include/thin_c_abi
    ${ABI_ROOT}/src
    ${STABLE_ROOT}/src
    ${STABLE_ROOT}/src/orchestration/system_actor
    ${STABLE_ROOT}/src/core/ipc_physical_core
    ${STABLE_ROOT}/src/domain/supporting_types
    ${STABLE_ROOT}/src/domain/file_mapper
    ${STABLE_ROOT}/src/domain/segmentor
)

target_compile_definitions(shared_memory_extensions_scenarios PRIVATE THIN_C_ABI_BUILDING_DLL)
