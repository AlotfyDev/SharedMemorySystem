#pragma once
#include "actor_views.hpp"

namespace ipc::system_actor
{
    struct extension_readiness_projection final
    {
        static constexpr bool is_runtime_backed_ready(const access_readiness_view& view) noexcept
        {
            return view.mapper_available != 0U && view.backing_ready != 0U;
        }

        static constexpr bool is_unavailable_after_close(const access_readiness_view& view) noexcept
        {
            return view.mapper_available == 0U && view.backing_ready == 0U;
        }
    };
}