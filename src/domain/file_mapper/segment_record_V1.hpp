#pragma once

#include "types.hpp"

#include <cstdint>
#include <type_traits>

namespace ipc::physical_core {

/**
 * 1. File Purpose
 * 1.1. Defines raw physical records and state enums.
 */

enum class SegmentState : std::uint8_t {
    allocated_unattached = 0,
    allocated_attached = 1,
    freed = 2
};

struct SegmentRecord final {
    SegmentId id{};
    Offset offset{};
    Size size{};
    SegmentState state{SegmentState::allocated_unattached};
};

struct FreeExtent final {
    Offset offset{};
    Size size{};
};

static_assert(std::is_standard_layout_v<SegmentRecord>);
static_assert(std::is_trivially_copyable_v<SegmentRecord>);
static_assert(std::is_standard_layout_v<FreeExtent>);
static_assert(std::is_trivially_copyable_v<FreeExtent>);

} // namespace ipc::physical_core
