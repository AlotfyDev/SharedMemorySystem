cmake_minimum_required(VERSION 3.16)

project(BoundaryConditionsScenarios)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add the executable
add_executable(boundary_conditions_scenarios
    boundary_conditions_scenarios_runner.cpp
)

# Link against the thin_c_abi library
target_link_libraries(boundary_conditions_scenarios
    thin_c_abi
)

# Include directories
target_include_directories(boundary_conditions_scenarios PRIVATE
    ../../../include
)