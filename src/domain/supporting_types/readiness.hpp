#pragma once
#include <cstdint>

namespace ipc::physical_core
{
    struct readiness final
    {
        std::uint32_t mapper_available{0};
        std::uint32_t backing_ready{0};
        std::uint32_t owner_model_single_writer{1};
        std::uint32_t serialized_mutation_required{1};
    };
}