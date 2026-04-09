# CMake generated Testfile for 
# Source directory: D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/ffi
# Build directory: D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/ci/_build/tests/ffi
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[FFI_PY_E2E_001]=] "C:/ProgramData/anaconda3/python.exe" "-m" "bindings.python_ffi.verify_runtime" "--dll" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../artifacts/bin/thin_c_abi.dll" "--outdir" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../tests/ffi/certification_output")
set_tests_properties([=[FFI_PY_E2E_001]=] PROPERTIES  ENVIRONMENT "PYTHONPATH=D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/.." _BACKTRACE_TRIPLES "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/ffi/CMakeLists.txt;8;add_test;D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/ffi/CMakeLists.txt;0;")
add_test([=[FFI_CS_E2E_001]=] "dotnet" "run" "--project" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../bindings/csharp_ffi/RuntimeRunner/RuntimeRunner.csproj" "--" "--dll" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../artifacts/bin/thin_c_abi.dll" "--out" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../tests/ffi/certification_output")
set_tests_properties([=[FFI_CS_E2E_001]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/ffi/CMakeLists.txt;22;add_test;D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/ffi/CMakeLists.txt;0;")
