#pragma once
#include "file_backing_runtime.hpp"
#include "readiness.hpp"
#include "result.hpp"
#include "segmentor.hpp"
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace ipc::physical_core
{
    class FileMapper final
    {
    public:
        explicit FileMapper(mapper_id id) noexcept : id_(id) {}

        [[nodiscard]] mapper_id id() const noexcept { return id_; }

        [[nodiscard]] result configure_backing_policy(const file_backing_policy& policy) noexcept
        {
            auto vr = validate_file_policy(policy);
            if (vr.failed()) { return vr; }
            if (opened_ != 0U) { return result::make(result_code::invalid_state); }
            backing_policy_ = policy;
            return result::success();
        }

        [[nodiscard]] result configure_runtime_capacity(memory_size capacity) noexcept
        {
            if (opened_ != 0U) { return result::make(result_code::invalid_state); }
            if (capacity == 0U) { return result::make(result_code::invalid_argument); }
            runtime_capacity_ = capacity;
            return result::success();
        }

        [[nodiscard]] result open() noexcept
        {
            if (opened_ != 0U) { return result::make(result_code::invalid_state); }
            if (runtime_capacity_ == 0U) { return result::make(result_code::invalid_argument); }
            auto rr = runtime_.open(backing_policy_, runtime_capacity_);
            if (rr.failed()) { return rr; }

            if (runtime_.file_backed())
            {
                auto meta = runtime_.take_loaded_metadata();
                if (!meta.empty())
                {
                    auto pr = restore_metadata(meta.data(), meta.size());
                    if (pr.failed()) { (void)runtime_.close(); return pr; }
                }
            }

            opened_ = 1U;
            return result::success();
        }

        [[nodiscard]] result close() noexcept
        {
            if (opened_ == 0U) { return result::make(result_code::invalid_state); }
            // Ensure metadata is flushed for file-backed mode before closing.
            auto fr = flush();
            if (fr.failed()) { return fr; }
            auto rr = runtime_.close();
            if (rr.failed()) { return rr; }
            opened_ = 0U;
            return result::success();
        }

        // Durability hook: allow explicit flush without closing the mapper.
        // Used by durability runner to validate "flush then crash then reopen" semantics.
        [[nodiscard]] result flush() noexcept
        {
            if (opened_ == 0U) { return result::make(result_code::invalid_state); }
            auto meta = serialize_metadata();
            return runtime_.flush_with_metadata(meta.empty() ? nullptr : meta.data(), meta.size());
        }

        [[nodiscard]] readiness access_readiness() const noexcept
        {
            readiness r{};
            r.mapper_available = opened_;
            r.backing_ready = (opened_ != 0U && runtime_.ready()) ? 1U : 0U;
            return r;
        }

        [[nodiscard]] backing_mode configured_backing_mode() const noexcept
        {
            return backing_policy_.mode;
        }

        [[nodiscard]] bool deletion_ready() const noexcept
        {
            return segmentors_.empty();
        }

        [[nodiscard]] file_backing_runtime::byte* data() noexcept { return runtime_.data(); }
        [[nodiscard]] const file_backing_runtime::byte* data() const noexcept { return runtime_.data(); }
        [[nodiscard]] memory_size runtime_size() const noexcept { return runtime_.size(); }

        [[nodiscard]] Segmentor* find_segmentor(segmentor_id id) noexcept
        {
            auto it = segmentors_.find(id);
            return it == segmentors_.end() ? nullptr : &it->second;
        }

        [[nodiscard]] result create_segmentor(segmentor_id id, memory_offset base, memory_size capacity) noexcept
        {
            if (segmentors_.find(id) != segmentors_.end()) { return result::make(result_code::already_exists); }
            segmentors_.emplace(id, Segmentor{id, base, capacity});
            return result::success();
        }

        [[nodiscard]] result delete_segmentor(segmentor_id id) noexcept
        {
            auto it = segmentors_.find(id);
            if (it == segmentors_.end()) { return result::make(result_code::not_found); }
            if (!it->second.empty_for_deletion())
            {
                return result::make(result_code::blocked_by_children);
            }
            segmentors_.erase(it);
            return result::success();
        }

        [[nodiscard]] std::vector<segmentor_id> segmentor_ids() const
        {
            std::vector<segmentor_id> out{};
            out.reserve(segmentors_.size());
            for (const auto& kv : segmentors_) { out.push_back(kv.first); }
            return out;
        }

    private:
        [[nodiscard]] std::vector<file_backing_runtime::byte> serialize_metadata() const
        {
            using byte = file_backing_runtime::byte;
            std::vector<byte> out{};

            const auto push_u32 = [&](std::uint32_t v) {
                for (int i = 0; i < 4; ++i) out.push_back(static_cast<byte>((v >> (i * 8)) & 0xFFU));
            };
            const auto push_u64 = [&](std::uint64_t v) {
                for (int i = 0; i < 8; ++i) out.push_back(static_cast<byte>((v >> (i * 8)) & 0xFFU));
            };
            const auto push_magic = [&](const char m[4]) {
                out.push_back(static_cast<byte>(m[0]));
                out.push_back(static_cast<byte>(m[1]));
                out.push_back(static_cast<byte>(m[2]));
                out.push_back(static_cast<byte>(m[3]));
            };

            // Format: magic "FMv1" + version + segmentor_count + segmentors...
            push_magic("FMv1");
            push_u32(1U);
            push_u32(static_cast<std::uint32_t>(segmentors_.size()));

            for (const auto& kv : segmentors_)
            {
                const auto& s = kv.second;
                push_u64(static_cast<std::uint64_t>(s.id()));
                push_u64(static_cast<std::uint64_t>(s.base_offset()));
                push_u64(static_cast<std::uint64_t>(s.capacity()));

                const auto segs = s.dump_segments();
                const auto pkgs = s.dump_packages();

                push_u32(static_cast<std::uint32_t>(segs.size()));
                push_u32(static_cast<std::uint32_t>(pkgs.size()));

                for (const auto& sd : segs)
                {
                    push_u64(static_cast<std::uint64_t>(sd.id));
                    push_u64(static_cast<std::uint64_t>(sd.offset));
                    push_u64(static_cast<std::uint64_t>(sd.size));
                    push_u32(static_cast<std::uint32_t>(sd.attached));
                }

                for (const auto& pd : pkgs)
                {
                    push_u64(static_cast<std::uint64_t>(pd.id));
                    push_u32(static_cast<std::uint32_t>(pd.members.size()));
                    for (const auto sid : pd.members)
                    {
                        push_u64(static_cast<std::uint64_t>(sid));
                    }
                }
            }

            return out;
        }

        [[nodiscard]] result restore_metadata(const file_backing_runtime::byte* data, const std::size_t n) noexcept
        {
            if (data == nullptr || n < 12U) { return result::make(result_code::io_failure); }

            auto rd = [&](std::size_t off, void* dst, std::size_t len) -> bool {
                if (off + len > n) return false;
                std::memcpy(dst, data + off, len);
                return true;
            };

            char magic[4]{};
            if (!rd(0U, magic, 4U)) return result::make(result_code::io_failure);
            if (!(magic[0] == 'F' && magic[1] == 'M' && magic[2] == 'v' && magic[3] == '1'))
            {
                return result::make(result_code::io_failure);
            }

            std::uint32_t ver = 0;
            std::uint32_t segor_count = 0;
            if (!rd(4U, &ver, 4U)) return result::make(result_code::io_failure);
            if (!rd(8U, &segor_count, 4U)) return result::make(result_code::io_failure);
            if (ver != 1U) return result::make(result_code::io_failure);

            std::size_t off = 12U;
            segmentors_.clear();

            for (std::uint32_t i = 0; i < segor_count; ++i)
            {
                std::uint64_t sid = 0, base = 0, cap = 0;
                std::uint32_t seg_count = 0, pkg_count = 0;
                if (!rd(off, &sid, 8U)) return result::make(result_code::io_failure);
                off += 8U;
                if (!rd(off, &base, 8U)) return result::make(result_code::io_failure);
                off += 8U;
                if (!rd(off, &cap, 8U)) return result::make(result_code::io_failure);
                off += 8U;
                if (!rd(off, &seg_count, 4U)) return result::make(result_code::io_failure);
                off += 4U;
                if (!rd(off, &pkg_count, 4U)) return result::make(result_code::io_failure);
                off += 4U;

                Segmentor seg{static_cast<segmentor_id>(sid), static_cast<memory_offset>(base), static_cast<memory_size>(cap)};

                std::vector<Segmentor::persisted_segment> segs{};
                segs.reserve(seg_count);
                for (std::uint32_t s = 0; s < seg_count; ++s)
                {
                    std::uint64_t id = 0, o = 0, sz = 0;
                    std::uint32_t attached = 0;
                    if (!rd(off, &id, 8U)) return result::make(result_code::io_failure);
                    off += 8U;
                    if (!rd(off, &o, 8U)) return result::make(result_code::io_failure);
                    off += 8U;
                    if (!rd(off, &sz, 8U)) return result::make(result_code::io_failure);
                    off += 8U;
                    if (!rd(off, &attached, 4U)) return result::make(result_code::io_failure);
                    off += 4U;
                    segs.push_back(Segmentor::persisted_segment{static_cast<segment_id>(id), static_cast<memory_offset>(o), static_cast<memory_size>(sz), attached});
                }

                std::vector<Segmentor::persisted_package> pkgs{};
                pkgs.reserve(pkg_count);
                for (std::uint32_t p = 0; p < pkg_count; ++p)
                {
                    std::uint64_t pid = 0;
                    std::uint32_t mc = 0;
                    if (!rd(off, &pid, 8U)) return result::make(result_code::io_failure);
                    off += 8U;
                    if (!rd(off, &mc, 4U)) return result::make(result_code::io_failure);
                    off += 4U;
                    Segmentor::persisted_package pp{};
                    pp.id = static_cast<package_id>(pid);
                    pp.members.reserve(mc);
                    for (std::uint32_t k = 0; k < mc; ++k)
                    {
                        std::uint64_t msid = 0;
                        if (!rd(off, &msid, 8U)) return result::make(result_code::io_failure);
                        off += 8U;
                        pp.members.push_back(static_cast<segment_id>(msid));
                    }
                    pkgs.push_back(std::move(pp));
                }

                auto rr = seg.restore_from_persisted(segs, pkgs);
                if (rr.failed()) { return rr; }

                segmentors_.emplace(static_cast<segmentor_id>(sid), std::move(seg));
            }

            return result::success();
        }

        mapper_id id_{0};
        std::uint32_t opened_{0};
        memory_size runtime_capacity_{0};
        file_backing_policy backing_policy_{};
        file_backing_runtime runtime_{};
        std::unordered_map<segmentor_id, Segmentor> segmentors_{};
    };
}
