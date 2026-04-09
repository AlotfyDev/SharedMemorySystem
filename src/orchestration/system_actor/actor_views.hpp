#pragma once
#include <cstdint>

namespace ipc::system_actor
{
    struct mapper_status_view final
    {
        std::uint64_t id{0};
        std::uint32_t opened{0};
        std::uint32_t backing_ready{0};
        std::uint32_t deletion_ready{0};
        std::uint32_t backing_mode{0};
    };

    struct access_readiness_view final
    {
        std::uint64_t mapper{0};
        std::uint32_t mapper_available{0};
        std::uint32_t backing_ready{0};
        std::uint32_t owner_model_single_writer{1};
        std::uint32_t serialized_mutation_required{1};
    };

    struct segment_status_view final
    {
        std::uint64_t id{0};
        std::uint64_t offset{0};
        std::uint64_t size{0};
        std::uint32_t attached{0};
    };

    struct package_status_view final
    {
        std::uint64_t id{0};
        std::uint32_t empty{1};
        std::uint64_t membership_count{0};
    };
}