#pragma once
#include <cstdint>

namespace ipc::physical_core
{
    using mapper_id = std::uint64_t;
    using segmentor_id = std::uint64_t;
    using package_id = std::uint64_t;
    using segment_id = std::uint64_t;
    using memory_offset = std::uint64_t;
    using memory_size = std::uint64_t;
}