#pragma once

#include "Actor_Result/actor_result.hpp"
#include "actor_views.hpp"
#include "central_admin.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <unordered_map>

namespace ipc::system_actor
{
    // Glue layer between the in-process actor orchestration and the physical core.
    // - Owns small translation utilities (physical_core::result -> actor_result).
    // - Owns view mappers (physical state -> actor_views).
    // - Owns any actor-level stable string storage (e.g. backing policy paths).
    class binding_context final
    {
    public:
        explicit binding_context(ipc::physical_core::CentralAdmin& root) noexcept
            : root_(root)
        {
        }

        [[nodiscard]] ipc::physical_core::CentralAdmin& root() noexcept { return root_; }

        [[nodiscard]] ipc::physical_core::FileMapper* resolve_mapper(std::uint64_t id) noexcept
        {
            return root_.find_mapper(id);
        }

        [[nodiscard]] ipc::physical_core::Segmentor* resolve_segmentor(std::uint64_t mid, std::uint64_t sid) noexcept
        {
            auto* mapper = root_.find_mapper(mid);
            return mapper == nullptr ? nullptr : mapper->find_segmentor(sid);
        }

        // Keep a stable, owned backing-path C string for the given mapper id.
        // This enables file_backed policy configuration without returning dangling pointers.
        [[nodiscard]] const char* ensure_default_backing_path(std::uint64_t mapper_id) noexcept
        {
            auto it = backing_paths_.find(mapper_id);
            if (it != backing_paths_.end()) { return it->second.c_str(); }

            // Prefer OS temp directory (stable across varying CWDs during tests).
            std::string path_str{};
            try
            {
                const auto base = std::filesystem::temp_directory_path() / "SharedMemorySystem";
                std::error_code ec{};
                std::filesystem::create_directories(base, ec);

                const auto p = base / ("mapper_" + std::to_string(mapper_id) + ".bin");
                path_str = p.string();
            }
            catch (...)
            {
                // Best-effort fallback (relative path).
                path_str = "mapper_" + std::to_string(mapper_id) + ".bin";
            }

            auto [ins_it, _] = backing_paths_.emplace(mapper_id, std::move(path_str));
            return ins_it->second.c_str();
        }

        [[nodiscard]] actor_result translate(ipc::physical_core::result r) const noexcept
        {
            using pc = ipc::physical_core::result_code;
            switch (r.code)
            {
                case pc::ok: return actor_result::success();
                case pc::not_found: return actor_result::make(actor_result_code::not_found);
                case pc::already_exists: return actor_result::make(actor_result_code::already_exists);
                case pc::invalid_argument: return actor_result::make(actor_result_code::invalid_argument);
                case pc::invalid_state: return actor_result::make(actor_result_code::invalid_state);
                case pc::insufficient_space: return actor_result::make(actor_result_code::insufficient_space);
                case pc::blocked_by_children: return actor_result::make(actor_result_code::blocked_by_children);
                case pc::mapper_unavailable: return actor_result::make(actor_result_code::mapper_unavailable);
                case pc::backing_unavailable: return actor_result::make(actor_result_code::backing_unavailable);
                case pc::access_not_ready: return actor_result::make(actor_result_code::access_not_ready);
                case pc::path_invalid: return actor_result::make(actor_result_code::path_invalid);
                case pc::io_failure: return actor_result::make(actor_result_code::io_failure);
                case pc::persistence_unavailable: return actor_result::make(actor_result_code::persistence_unavailable);
                case pc::duplicate_membership: return actor_result::make(actor_result_code::duplicate_membership);
                case pc::attached_segment: return actor_result::make(actor_result_code::attached_segment);
                default: return actor_result::make(actor_result_code::not_implemented);
            }
        }

        [[nodiscard]] mapper_status_view map_mapper_view(std::uint64_t id) noexcept
        {
            mapper_status_view v{};
            v.id = id;
            auto* mapper = root_.find_mapper(id);
            if (mapper == nullptr) { return v; }

            const auto ready = mapper->access_readiness();
            v.opened = ready.mapper_available;
            v.backing_ready = ready.backing_ready;
            v.deletion_ready = mapper->deletion_ready() ? 1U : 0U;
            v.backing_mode = static_cast<std::uint32_t>(mapper->configured_backing_mode());
            return v;
        }

        [[nodiscard]] access_readiness_view map_access_readiness(std::uint64_t id) noexcept
        {
            access_readiness_view v{};
            v.mapper = id;
            auto* mapper = root_.find_mapper(id);
            if (mapper == nullptr) { return v; }

            const auto r = mapper->access_readiness();
            v.mapper_available = r.mapper_available;
            v.backing_ready = r.backing_ready;
            v.owner_model_single_writer = r.owner_model_single_writer;
            v.serialized_mutation_required = r.serialized_mutation_required;
            return v;
        }

        [[nodiscard]] segment_status_view map_segment_view(std::uint64_t mid, std::uint64_t sid, std::uint64_t gid) noexcept
        {
            segment_status_view v{};
            auto* seg = resolve_segmentor(mid, sid);
            if (seg == nullptr) { return v; }
            auto* desc = seg->find_segment(gid);
            if (desc == nullptr) { return v; }

            v.id = desc->id;
            v.offset = desc->offset;
            v.size = desc->size;
            v.attached = desc->attached;
            return v;
        }

        [[nodiscard]] package_status_view map_package_view(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid) noexcept
        {
            package_status_view v{};
            auto* seg = resolve_segmentor(mid, sid);
            if (seg == nullptr) { return v; }
            auto* pkg = seg->find_package(pid);
            if (pkg == nullptr) { return v; }

            v.id = pkg->id();
            v.empty = pkg->empty() ? 1U : 0U;
            v.membership_count = static_cast<std::uint64_t>(pkg->membership_count());
            return v;
        }

    private:
        ipc::physical_core::CentralAdmin& root_;
        std::unordered_map<std::uint64_t, std::string> backing_paths_{};
    };
}

