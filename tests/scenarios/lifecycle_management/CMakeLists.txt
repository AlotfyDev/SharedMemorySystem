cmake_minimum_required(VERSION 3.16)

project(LifecycleManagementScenarios)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add the executable
add_executable(lifecycle_management_scenarios
    lifecycle_management_scenarios_runner.cpp
)

# Link against the thin_c_abi library
target_link_libraries(lifecycle_management_scenarios
    thin_c_abi
)

# Include directories
target_include_directories(lifecycle_management_scenarios PRIVATE
    ../../../include
)