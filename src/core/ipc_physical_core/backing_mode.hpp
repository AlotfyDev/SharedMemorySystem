#pragma once
#include <cstdint>

namespace ipc::physical_core
{
    enum class backing_mode : std::uint32_t
    {
        none = 0,
        memory_only = 1,
        file_backed = 2
    };
}