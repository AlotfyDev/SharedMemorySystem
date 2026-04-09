#pragma once

#include <cstdint>

namespace ipc::physical_core {

/**
 * 1. File Purpose
 * 1.1. Defines mapper lifecycle control primitives.
 */

enum class MapperControlState : std::uint8_t {
    created_closed = 0,
    opened = 1,
    closed = 2
};

enum class MapperBackingMode : std::uint8_t {
    memory_only = 0,
    file_backed = 1
};

} // namespace ipc::physical_core
