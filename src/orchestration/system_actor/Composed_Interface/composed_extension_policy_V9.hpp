#pragma once
#include "actor_result.hpp"

namespace ipc::system_actor
{
    struct composed_extension_policy final
    {
        static constexpr bool should_stop_on_failure(const actor_result& r) noexcept
        {
            return r.failed();
        }

        static constexpr actor_result first_failure(const actor_result& r) noexcept
        {
            return r;
        }
    };
}
