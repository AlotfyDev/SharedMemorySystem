#pragma once
#include "backing_mode.hpp"
#include "result.hpp"
#include <cstdint>

namespace ipc::physical_core
{
    struct file_backing_policy final
    {
        backing_mode mode{backing_mode::none};
        const char* path{nullptr};
        std::uint32_t create_if_missing{0};
        std::uint32_t require_persistence{0};

        constexpr bool uses_file_backing() const noexcept
        {
            return mode == backing_mode::file_backed;
        }

        constexpr bool has_path() const noexcept
        {
            return path != nullptr && path[0] != 0;
        }
    };

    inline result validate_file_policy(const file_backing_policy& policy) noexcept
    {
        if (policy.uses_file_backing() && !policy.has_path())
        {
            return result::make(result_code::path_invalid);
        }

        if (policy.mode == backing_mode::none && policy.require_persistence != 0U)
        {
            return result::make(result_code::persistence_unavailable);
        }

        return result::success();
    }
}