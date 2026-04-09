#pragma once
#include "ids.hpp"
#include <cstdint>

namespace ipc::physical_core
{
    struct segment_descriptor final
    {
        segment_id id{0};
        memory_offset offset{0};
        memory_size size{0};
        std::uint32_t attached{0};
    };
}