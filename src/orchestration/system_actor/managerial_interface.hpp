#pragma once
#include "binding_context.hpp"
#include <vector>

namespace ipc::system_actor
{
    class managerial_interface final
    {
    public:
        explicit managerial_interface(binding_context& ctx) noexcept : ctx_(ctx) {}

        [[nodiscard]] actor_result create_segmentor(std::uint64_t mid, std::uint64_t sid, std::uint64_t base, std::uint64_t capacity) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(mid);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(mapper->create_segmentor(sid, base, capacity));
        }

        [[nodiscard]] actor_result delete_segmentor(std::uint64_t mid, std::uint64_t sid) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(mid);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(mapper->delete_segmentor(sid));
        }

        [[nodiscard]] actor_result create_package(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(seg->create_package(pid));
        }

        [[nodiscard]] actor_result delete_package(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(seg->delete_package(pid));
        }

        [[nodiscard]] actor_result allocate_segment(std::uint64_t mid, std::uint64_t sid, std::uint64_t gid, std::uint64_t size, std::uint64_t& out_offset) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(seg->allocate_segment(gid, size, out_offset));
        }

        [[nodiscard]] actor_result free_segment(std::uint64_t mid, std::uint64_t sid, std::uint64_t gid) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(seg->free_segment(gid));
        }

        [[nodiscard]] actor_result attach_segment(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(seg->attach_segment(pid, gid));
        }

        [[nodiscard]] actor_result detach_segment(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid) noexcept
        {
            auto* seg = ctx_.resolve_segmentor(mid, sid);
            if (seg == nullptr) { return actor_result::make(actor_result_code::not_found); }
            return ctx_.translate(seg->detach_segment(pid, gid));
        }

        // Alias surfaces (docs-level naming): attach/detach segment to/from package.
        [[nodiscard]] actor_result attach_segment_to_package(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid) noexcept
        {
            return attach_segment(mid, sid, pid, gid);
        }

        [[nodiscard]] actor_result detach_segment_from_package(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid) noexcept
        {
            return detach_segment(mid, sid, pid, gid);
        }

    private:
        binding_context& ctx_;
    };
}
