#pragma once
#include "readiness.hpp"

namespace ipc::physical_core
{
    struct extension_readiness_semantics final
    {
        static constexpr bool is_valid_file_backed_ready(const readiness& r) noexcept {
            return r.mapper_available != 0U && r.backing_ready != 0U;
        }
        static constexpr bool is_unavailable_after_close(const readiness& r) noexcept {
            return r.mapper_available == 0U && r.backing_ready == 0U;
        }
    };
}