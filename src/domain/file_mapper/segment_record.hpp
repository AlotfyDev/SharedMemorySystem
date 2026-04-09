#pragma once
#include "ids.hpp"
#include <cstdint>
#include <type_traits>

namespace ipc::physical_core
{
    enum class SegmentState : std::uint8_t
    {
        allocated_unattached = 0,
        allocated_attached = 1,
        freed = 2
    };

    struct SegmentRecord final
    {
        segment_id id{};
        memory_offset offset{};
        memory_size size{};
        SegmentState state{SegmentState::allocated_unattached};
    };

    struct FreeExtent final
    {
        memory_offset offset{};
        memory_size size{};
    };

    static_assert(std::is_standard_layout_v<SegmentRecord>);
    static_assert(std::is_trivially_copyable_v<SegmentRecord>);
    static_assert(std::is_standard_layout_v<FreeExtent>);
    static_assert(std::is_trivially_copyable_v<FreeExtent>);
}