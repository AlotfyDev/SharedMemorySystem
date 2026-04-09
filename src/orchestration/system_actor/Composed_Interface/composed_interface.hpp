#pragma once
#include "administrative_interface.hpp"
#include "managerial_interface.hpp"
#include "query_interface.hpp"

namespace ipc::system_actor
{
    class composed_interface final
    {
    public:
        composed_interface(administrative_interface& admin, managerial_interface& mgr, query_interface& qry) noexcept
            : admin_(admin), mgr_(mgr), qry_(qry)
        {
        }

        [[nodiscard]] actor_result create_and_open_mapper(std::uint64_t id) noexcept
        {
            const auto r1 = admin_.create_mapper(id);
            if (r1.failed()) { return r1; }
            return admin_.open_mapper(id);
        }

        [[nodiscard]] actor_result create_segmentor_and_package(std::uint64_t mid, std::uint64_t sid, std::uint64_t base, std::uint64_t capacity, std::uint64_t pid) noexcept
        {
            const auto r1 = mgr_.create_segmentor(mid, sid, base, capacity);
            if (r1.failed()) { return r1; }
            return mgr_.create_package(mid, sid, pid);
        }

        [[nodiscard]] actor_result allocate_segment_and_attach(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid, std::uint64_t size, std::uint64_t& out_offset) noexcept
        {
            const auto r1 = mgr_.allocate_segment(mid, sid, gid, size, out_offset);
            if (r1.failed()) { return r1; }
            return mgr_.attach_segment(mid, sid, pid, gid);
        }

        [[nodiscard]] actor_result detach_segment_and_free(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid) noexcept
        {
            const auto r1 = mgr_.detach_segment(mid, sid, pid, gid);
            if (r1.failed()) { return r1; }
            return mgr_.free_segment(mid, sid, gid);
        }

        [[nodiscard]] actor_result create_package_and_attach_segment(std::uint64_t mid, std::uint64_t sid, std::uint64_t pid, std::uint64_t gid) noexcept
        {
            const auto r1 = mgr_.create_package(mid, sid, pid);
            if (r1.failed()) { return r1; }
            return mgr_.attach_segment(mid, sid, pid, gid);
        }

        [[nodiscard]] actor_result close_and_delete_mapper_if_ready(std::uint64_t id) noexcept
        {
            // If mapper has children, deletion will be blocked; this is the explicit gate.
            auto* mapper = admin_.context().resolve_mapper(id);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }
            if (!mapper->deletion_ready()) { return actor_result::make(actor_result_code::blocked_by_children); }

            const auto close_r = admin_.close_mapper(id);
            if (close_r.failed() && close_r.code != actor_result_code::invalid_state) { return close_r; }
            return admin_.delete_mapper(id);
        }

        [[nodiscard]] actor_result allocate_attach_and_query(
            std::uint64_t mid,
            std::uint64_t sid,
            std::uint64_t pid,
            std::uint64_t gid,
            std::uint64_t size,
            std::uint64_t& out_offset,
            segment_status_view& out_view) noexcept
        {
            const auto r1 = allocate_segment_and_attach(mid, sid, pid, gid, size, out_offset);
            if (r1.failed()) { return r1; }
            return qry_.query_segment_by_id(mid, sid, gid, out_view);
        }

    private:
        administrative_interface& admin_;
        managerial_interface& mgr_;
        query_interface& qry_;
    };
}
