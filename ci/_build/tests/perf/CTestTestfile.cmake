# CMake generated Testfile for 
# Source directory: D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/perf
# Build directory: D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/ci/_build/tests/perf
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[PERF_CORE_001]=] "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/ci/_build/tests/perf/bench_core_ops.exe" "--out" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../tests/perf/certification_output/Perf_Summary.csv" "--iters" "2000")
set_tests_properties([=[PERF_CORE_001]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/perf/CMakeLists.txt;61;add_test;D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/perf/CMakeLists.txt;0;")
add_test([=[STRESS_MEM_001]=] "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/ci/_build/tests/perf/stress_mem_runner.exe" "--out" "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/../tests/perf/certification_output/StressMem_Summary.csv" "--seed" "1" "--steps" "20000")
set_tests_properties([=[STRESS_MEM_001]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/perf/CMakeLists.txt;66;add_test;D:/CppBridgeVSC/SharedMemory/02.00_SharedMemorySystem_Stable_ObjectDriven/tests/perf/CMakeLists.txt;0;")
