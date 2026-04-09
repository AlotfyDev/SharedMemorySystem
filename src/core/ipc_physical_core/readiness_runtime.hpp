#pragma once
#include "readiness.hpp"

namespace ipc::physical_core
{
    inline readiness make_ready() noexcept
    {
        readiness r{};
        r.mapper_available = 1;
        r.backing_ready = 1;
        return r;
    }
}
