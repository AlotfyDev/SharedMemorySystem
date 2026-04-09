#pragma once
#include "actor_result.hpp"

namespace ipc::system_actor
{
    struct extension_actor_result_semantics final
    {
        static constexpr actor_result insufficient_space() noexcept
        {
            return actor_result::make(actor_result_code::insufficient_space);
        }

        static constexpr actor_result duplicate_membership() noexcept
        {
            return actor_result::make(actor_result_code::duplicate_membership);
        }

        static constexpr actor_result absent_detach_membership() noexcept
        {
            return actor_result::make(actor_result_code::not_found);
        }
    };
}