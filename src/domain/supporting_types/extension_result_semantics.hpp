#pragma once
#include "result.hpp"

namespace ipc::physical_core
{
    struct extension_result_semantics final
    {
        static constexpr result insufficient_space() noexcept { return result::make(result_code::insufficient_space); }
        static constexpr result duplicate_membership() noexcept { return result::make(result_code::duplicate_membership); }
        static constexpr result absent_detach_membership() noexcept { return result::make(result_code::not_found); }
    };
}