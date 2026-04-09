#pragma once
#include "result.hpp"

namespace ipc::physical_core
{
    struct lifecycle
    {
        static result ensure_can_delete_mapper(bool has_children) noexcept
        {
            if (has_children)
                return result::make(result_code::blocked_by_children);
            return result::success();
        }
    };
}
