cmake_minimum_required(VERSION 3.20)

set(SHM_DUR_OUT_DIR "${SHM_STABLE_ROOT}/tests/durability/certification_output")
set(SHM_DUR_TMP_DIR "${SHM_STABLE_ROOT}/tests/durability/_tmp")

add_executable(durability_runner
  durability_runner.cpp
)

target_include_directories(durability_runner PRIVATE
  "${SHM_STABLE_ROOT}/src"
  "${SHM_STABLE_ROOT}/src/core/ipc_physical_core"
  "${SHM_STABLE_ROOT}/src/domain/file_mapper"
  "${SHM_STABLE_ROOT}/src/domain/segmentor"
  "${SHM_STABLE_ROOT}/src/domain/supporting_types"
)

target_link_libraries(durability_runner PRIVATE
  shm_warnings
)

add_test(
  NAME DUR_001
  COMMAND durability_runner
    --out "${SHM_DUR_OUT_DIR}/Durability_Certification_DUR_001.csv"
    --summary "${SHM_DUR_OUT_DIR}/Durability_Summary_DUR_001.csv"
    --tmp "${SHM_DUR_TMP_DIR}"
)

add_test(
  NAME DUR_002
  COMMAND durability_runner
    --case journaling
    --out "${SHM_DUR_OUT_DIR}/Durability_Certification_DUR_002.csv"
    --summary "${SHM_DUR_OUT_DIR}/Durability_Summary_DUR_002.csv"
    --tmp "${SHM_DUR_TMP_DIR}"
)

add_test(
  NAME DUR_003
  COMMAND durability_runner
    --case persist_fail
    --out "${SHM_DUR_OUT_DIR}/Durability_Certification_DUR_003.csv"
    --summary "${SHM_DUR_OUT_DIR}/Durability_Summary_DUR_003.csv"
    --tmp "${SHM_DUR_TMP_DIR}"
)

add_test(
  NAME DUR_004
  COMMAND durability_runner
    --case persistence_flush
    --out "${SHM_DUR_OUT_DIR}/Durability_Certification_DUR_004.csv"
    --summary "${SHM_DUR_OUT_DIR}/Durability_Summary_DUR_004.csv"
    --tmp "${SHM_DUR_TMP_DIR}"
)

add_test(
  NAME DUR_005
  COMMAND durability_runner
    --case persistence_journaling
    --out "${SHM_DUR_OUT_DIR}/Durability_Certification_DUR_005.csv"
    --summary "${SHM_DUR_OUT_DIR}/Durability_Summary_DUR_005.csv"
    --tmp "${SHM_DUR_TMP_DIR}"
)

target_compile_definitions(durability_runner PRIVATE
  SHM_DURABILITY_FAULT_INJECT
)
