cmake_minimum_required(VERSION 3.20)

set(SHM_ABI_HARD_OUT_DIR "${SHM_STABLE_ROOT}/tests/abi_hardening/certification_output")

add_executable(abi_campaign_runner
  abi_campaign_runner.cpp
)

target_include_directories(abi_campaign_runner PRIVATE
  "${SHM_STABLE_ROOT}/src/interop/thin_c_abi/include"
)

target_link_libraries(abi_campaign_runner PRIVATE
  thin_c_abi
  shm_warnings
)

# Ensure runner can execute under CTest (DLL next to exe).
add_custom_command(TARGET abi_campaign_runner POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:thin_c_abi>" "$<TARGET_FILE_DIR:abi_campaign_runner>/"
  VERBATIM
)

if (CMAKE_CXX_COMPILER MATCHES "msys64.*/mingw64")
  get_filename_component(SHM_MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
  foreach(dep IN ITEMS libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
    if (EXISTS "${SHM_MINGW_BIN_DIR}/${dep}")
      add_custom_command(TARGET abi_campaign_runner POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SHM_MINGW_BIN_DIR}/${dep}" "$<TARGET_FILE_DIR:abi_campaign_runner>/"
        VERBATIM
      )
    endif()
  endforeach()
endif()

add_test(
  NAME ABI_CAMPAIGN_001
  COMMAND abi_campaign_runner
    --out "${SHM_ABI_HARD_OUT_DIR}/AbiCampaign_Certification.csv"
    --summary "${SHM_ABI_HARD_OUT_DIR}/AbiCampaign_Summary.csv"
    --seconds 5
    --seeds 10
)

