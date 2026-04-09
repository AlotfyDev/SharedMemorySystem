# CMake generated Testfile for 
# Source directory: D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/abi_hardening
# Build directory: D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/ci/_build/tests/abi_hardening
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[ABI_CAMPAIGN_001]=] "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/ci/_build/tests/abi_hardening/abi_campaign_runner.exe" "--out" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../tests/abi_hardening/certification_output/AbiCampaign_Certification.csv" "--summary" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../tests/abi_hardening/certification_output/AbiCampaign_Summary.csv" "--seconds" "5" "--seeds" "10")
set_tests_properties([=[ABI_CAMPAIGN_001]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/abi_hardening/CMakeLists.txt;36;add_test;D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/abi_hardening/CMakeLists.txt;0;")
