cmake_minimum_required(VERSION 3.16)

project(CoreFunctionalityScenarios)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add the executable
add_executable(core_functionality_scenarios
    core_functionality_scenarios_runner.cpp
)

# Link against the thin_c_abi library
target_link_libraries(core_functionality_scenarios
    thin_c_abi
)

# Include directories
target_include_directories(core_functionality_scenarios PRIVATE
    ../../../include
)