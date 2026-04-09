#pragma once
#include "binding_context.hpp"
#include <vector>

namespace ipc::system_actor
{
    class query_interface final
    {
    public:
        explicit query_interface(binding_context& ctx) noexcept : ctx_(ctx) {}

        [[nodiscard]] actor_result query_mapper_status(std::uint64_t id, mapper_status_view& out_view) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(id);
            if (mapper == nullptr)
            {
                return actor_result::make(actor_result_code::not_found);
            }
            out_view = ctx_.map_mapper_view(id);
            return actor_result::success();
        }

        // Alias surface: docs refer to this as query_mapper_state(...).
        [[nodiscard]] actor_result query_mapper_state(std::uint64_t id, mapper_status_view& out_view) noexcept
        {
            return query_mapper_status(id, out_view);
        }

        [[nodiscard]] actor_result query_mapper_availability(std::uint64_t id, std::uint32_t& out_available) noexcept
        {
            mapper_status_view v{};
            auto r = query_mapper_status(id, v);
            if (r.failed()) { return r; }
            out_available = v.opened;
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_mapper_backing_mode(std::uint64_t id, std::uint32_t& out_mode) noexcept
        {
            mapper_status_view v{};
            auto r = query_mapper_status(id, v);
            if (r.failed()) { return r; }
            out_mode = v.backing_mode;
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_mapper_deletion_readiness(std::uint64_t id, std::uint32_t& out_ready) noexcept
        {
            mapper_status_view v{};
            auto r = query_mapper_status(id, v);
            if (r.failed()) { return r; }
            out_ready = v.deletion_ready;
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_access_readiness(std::uint64_t id, access_readiness_view& out_view) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(id);
            if (mapper == nullptr)
            {
                return actor_result::make(actor_result_code::not_found);
            }
            out_view = ctx_.map_access_readiness(id);
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_segment_state(std::uint64_t mid, std::uint64_t sid, std::uint64_t gid, segment_status_view& out_view) noexcept
        {
            return query_segment_by_id(mid, sid, gid, out_view);
        }

        [[nodiscard]] actor_result query_segment_attachment_state(std::uint64_t mid, std::uint64_t sid, std::uint64_t gid, std::uint32_t& out_attached) noexcept
        {
            segment_status_view v{};
            auto r = query_segment_by_id(mid, sid, gid, v);
            if (r.failed()) { return r; }
            out_attached = v.attached;
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_segment_by_id(std::uint64_t mid, std::uint64_t sid, std::uint64_t gid, segment_status_view& out_view) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr || seg->find_segment(gid) == nullptr)
            {
                return actor_result::make(actor_result_code::not_found);
            }
            out_view = ctx_.map_segment_view(mid, sid, gid);
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_segment_by_offset(std::uint64_t mid, std::uint64_t sid, std::uint64_t offset, segment_status_view& out_view) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr)
            {
                return actor_result::make(actor_result_code::not_found);
            }
            const auto* desc = seg->find_segment_by_offset(offset);
            if (desc == nullptr)
            {
                return actor_result::make(actor_result_code::not_found);
            }
            out_view = ctx_.map_segment_view(mid, sid, desc->id);
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_package(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, package_status_view& out_view) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr || seg->find_package(pid) == nullptr)
            {
                return actor_result::make(actor_result_code::not_found);
            }
            out_view = ctx_.map_package_view(mid, sid, pid);
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_package_empty(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint32_t& out_empty) noexcept
        {
            package_status_view v{};
            auto r = query_package(mid, sid, pid, v);
            if (r.failed()) { return r; }
            out_empty = v.empty;
            return actor_result::success();
        }

        [[nodiscard]] actor_result query_package_membership_count(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t& out_count) noexcept
        {
            package_status_view v{};
            auto r = query_package(mid, sid, pid, v);
            if (r.failed()) { return r; }
            out_count = v.membership_count;
            return actor_result::success();
        }

        [[nodiscard]] actor_result enumerate_mappers(std::vector<std::uint64_t>& out_ids) noexcept
        {
            out_ids = ctx_.root().mapper_ids();
            return actor_result::success();
        }

        [[nodiscard]] actor_result enumerate_segmentors(std::uint64_t mid, std::vector<std::uint64_t>& out_ids) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(mid);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }
            out_ids = mapper->segmentor_ids();
            return actor_result::success();
        }

        [[nodiscard]] actor_result enumerate_packages(std::uint64_t mid, std::uint64_t sid, std::vector<std::uint64_t>& out_ids) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            out_ids = seg->package_ids();
            return actor_result::success();
        }

        [[nodiscard]] actor_result enumerate_segments(std::uint64_t mid, std::uint64_t sid, std::vector<std::uint64_t>& out_ids) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            out_ids = seg->segment_ids();
            return actor_result::success();
        }

        [[nodiscard]] actor_result enumerate_package_segments(
            std::uint64_t mid,
            std::uint64_t sid,
            std::uint64_t pid,
            std::vector<std::uint64_t>& out_ids) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            out_ids = seg->package_segment_ids(pid);
            return actor_result::success();
        }

    private:
        binding_context& ctx_;
    };
}
