#pragma once
#include "result_code.hpp"

namespace ipc::physical_core
{
    struct result final
    {
        result_code code{result_code::ok};

        constexpr bool ok() const noexcept { return code == result_code::ok; }
        constexpr bool failed() const noexcept { return !ok(); }

        static constexpr result success() noexcept { return result{result_code::ok}; }
        static constexpr result make(result_code c) noexcept { return result{c}; }
    };

    template <typename T>
    struct value_result final
    {
        result_code code{result_code::ok};
        T value{};

        [[nodiscard]] bool ok() const noexcept { return code == result_code::ok; }
    };
}