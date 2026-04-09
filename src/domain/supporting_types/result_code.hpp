#pragma once
#include <cstdint>

namespace ipc::physical_core
{
    enum class result_code : std::uint32_t
    {
        ok = 0,
        not_found = 1,
        already_exists = 2,
        invalid_argument = 3,
        invalid_state = 4,
        insufficient_space = 5,
        duplicate_membership = 6,
        blocked_by_children = 7,
        mapper_unavailable = 8,
        backing_unavailable = 9,
        access_not_ready = 10,
        path_invalid = 11,
        io_failure = 12,
        persistence_unavailable = 13,
        attached_segment = 14,
        not_implemented = 15
    };
}