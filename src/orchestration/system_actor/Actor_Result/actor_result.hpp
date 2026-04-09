#pragma once
#include <cstdint>

namespace ipc::system_actor
{
    enum class actor_result_code : std::uint32_t
    {
        ok = 0,
        not_found = 1,
        already_exists = 2,
        invalid_argument = 3,
        invalid_state = 4,
        insufficient_space = 5,
        blocked_by_children = 6,
        mapper_unavailable = 7,
        backing_unavailable = 8,
        access_not_ready = 9,
        path_invalid = 10,
        io_failure = 11,
        persistence_unavailable = 12,
        duplicate_membership = 13,
        attached_segment = 14,
        not_implemented = 15
    };

    struct actor_result final
    {
        actor_result_code code{actor_result_code::ok};

        constexpr bool ok() const noexcept { return code == actor_result_code::ok; }
        constexpr bool failed() const noexcept { return !ok(); }

        static constexpr actor_result success() noexcept { return actor_result{actor_result_code::ok}; }
        static constexpr actor_result make(actor_result_code c) noexcept { return actor_result{c}; }
    };
}
