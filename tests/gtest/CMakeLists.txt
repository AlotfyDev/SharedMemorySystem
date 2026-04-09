cmake_minimum_required(VERSION 3.20)

include(GoogleTest)

set(SHM_STABLE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

add_executable(shm_unit_segmentor
  unit_segmentor_gtest.cpp
)

target_include_directories(shm_unit_segmentor PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor/Actor_Result"
)

target_link_libraries(shm_unit_segmentor PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

gtest_discover_tests(shm_unit_segmentor)

add_executable(shm_unit_file_mapper
  unit_file_mapper_gtest.cpp
)

target_include_directories(shm_unit_file_mapper PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
)

target_link_libraries(shm_unit_file_mapper PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

gtest_discover_tests(shm_unit_file_mapper)

add_executable(shm_unit_central_admin
  unit_central_admin_gtest.cpp
)

target_include_directories(shm_unit_central_admin PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor"
)

target_link_libraries(shm_unit_central_admin PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

gtest_discover_tests(shm_unit_central_admin)

add_executable(shm_it_system_actor
  it_system_actor_gtest.cpp
)

target_include_directories(shm_it_system_actor PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor/Actor_Result"
)

target_link_libraries(shm_it_system_actor PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

gtest_discover_tests(shm_it_system_actor)

add_executable(shm_contract_thin_c_abi
  contract_thin_c_abi_gtest.cpp
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_handles.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_administrative.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_managerial.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_query.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_enumeration.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_composed.cpp"
)

target_include_directories(shm_contract_thin_c_abi PRIVATE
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

target_link_libraries(shm_contract_thin_c_abi PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

target_compile_definitions(shm_contract_thin_c_abi PRIVATE
  THIN_C_ABI_BUILDING_DLL
)

gtest_discover_tests(shm_contract_thin_c_abi)

add_executable(shm_abi_abuse_thin_c_abi
  abi_abuse_thin_c_abi_gtest.cpp
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_handles.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_administrative.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_managerial.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_query.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_enumeration.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_composed.cpp"
)

target_include_directories(shm_abi_abuse_thin_c_abi PRIVATE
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

target_link_libraries(shm_abi_abuse_thin_c_abi PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

target_compile_definitions(shm_abi_abuse_thin_c_abi PRIVATE
  THIN_C_ABI_BUILDING_DLL
)

gtest_discover_tests(shm_abi_abuse_thin_c_abi)

add_executable(shm_abi_prop_thin_c_abi
  abi_property_thin_c_abi_gtest.cpp
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_handles.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_administrative.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_managerial.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_query.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_enumeration.cpp"
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/src/thin_c_abi_composed.cpp"
)

target_include_directories(shm_abi_prop_thin_c_abi PRIVATE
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

target_link_libraries(shm_abi_prop_thin_c_abi PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

target_compile_definitions(shm_abi_prop_thin_c_abi PRIVATE
  THIN_C_ABI_BUILDING_DLL
  SHM_STABLE_ROOT_DIR=\"${SHM_STABLE_ROOT}\"
)

gtest_discover_tests(shm_abi_prop_thin_c_abi)

add_executable(shm_it_cross_component
  it_cross_component_gtest.cpp
)

target_include_directories(shm_it_cross_component PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor/Actor_Result"
)

target_link_libraries(shm_it_cross_component PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

gtest_discover_tests(shm_it_cross_component)

add_executable(shm_contract_ffi
  contract_ffi_gtest.cpp
)

target_include_directories(shm_contract_ffi PRIVATE
  "${SHM_STABLE_ROOT}/src"
)

target_link_libraries(shm_contract_ffi PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

target_compile_definitions(shm_contract_ffi PRIVATE
  SHM_STABLE_ROOT_DIR=\"${SHM_STABLE_ROOT}\"
)

gtest_discover_tests(shm_contract_ffi)

add_executable(shm_contract_registries
  contract_registries_gtest.cpp
)

target_include_directories(shm_contract_registries PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor"
  "${SHM_STABLE_ROOT}/src/orchestration/system_actor/Actor_Result"
)

target_link_libraries(shm_contract_registries PRIVATE
  GTest::gtest
  GTest::gtest_main
  shm_warnings
)

gtest_discover_tests(shm_contract_registries)
