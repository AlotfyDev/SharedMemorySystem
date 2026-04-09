cmake_minimum_required(VERSION 3.16)

project(PerformanceMonitoringScenarios)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add the executable
add_executable(performance_monitoring_scenarios
    performance_monitoring_scenarios_runner.cpp
)

# Link against the thin_c_abi library
target_link_libraries(performance_monitoring_scenarios
    thin_c_abi
)

# Include directories
target_include_directories(performance_monitoring_scenarios PRIVATE
    ../../../include
)