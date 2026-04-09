cmake_minimum_required(VERSION 3.16)

project(ConfigurationVariationsScenarios)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add the executable
add_executable(configuration_variations_scenarios
    configuration_variations_scenarios_runner.cpp
)

# Link against the thin_c_abi library
target_link_libraries(configuration_variations_scenarios
    thin_c_abi
)

# Include directories
target_include_directories(configuration_variations_scenarios PRIVATE
    ../../../include
)