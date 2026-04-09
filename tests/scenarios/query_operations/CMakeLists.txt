cmake_minimum_required(VERSION 3.16)

project(QueryOperationsScenarios)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add the executable
add_executable(query_operations_scenarios
    query_operations_scenarios_runner.cpp
)

# Link against the thin_c_abi library
target_link_libraries(query_operations_scenarios
    thin_c_abi
)

# Include directories
target_include_directories(query_operations_scenarios PRIVATE
    ../../../include
)