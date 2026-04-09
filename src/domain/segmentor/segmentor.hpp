#pragma once
#include "result.hpp"
#include "segment_descriptor.hpp"
#include "segments_package.hpp"
#include <algorithm>
#include <unordered_map>
#include <vector>

namespace ipc::physical_core
{
    class Segmentor final
    {
    public:
        Segmentor(segmentor_id id, memory_offset base_offset, memory_size capacity) noexcept
            : id_(id), base_offset_(base_offset), capacity_(capacity)
        {
            free_extents_.push_back(extent{base_offset_, capacity_});
        }

        [[nodiscard]] segmentor_id id() const noexcept { return id_; }
        [[nodiscard]] memory_offset base_offset() const noexcept { return base_offset_; }
        [[nodiscard]] memory_size capacity() const noexcept { return capacity_; }
        [[nodiscard]] bool empty_for_deletion() const noexcept { return packages_.empty() && segments_.empty(); }

        [[nodiscard]] SegmentsPackage* find_package(package_id id) noexcept
        {
            auto it = packages_.find(id);
            return it == packages_.end() ? nullptr : &it->second;
        }

        [[nodiscard]] segment_descriptor* find_segment(segment_id id) noexcept
        {
            auto it = segments_.find(id);
            return it == segments_.end() ? nullptr : &it->second;
        }

        [[nodiscard]] segment_descriptor* find_segment_by_offset(memory_offset off) noexcept
        {
            for (auto& kv : segments_)
            {
                if (kv.second.offset == off) { return &kv.second; }
            }
            return nullptr;
        }

        [[nodiscard]] result create_package(package_id id) noexcept
        {
            if (packages_.find(id) != packages_.end()) { return result::make(result_code::already_exists); }
            packages_.emplace(id, SegmentsPackage{id});
            return result::success();
        }

        [[nodiscard]] result delete_package(package_id id) noexcept
        {
            auto it = packages_.find(id);
            if (it == packages_.end()) { return result::make(result_code::not_found); }
            if (!it->second.empty())
            {
                return result::make(result_code::blocked_by_children);
            }
            packages_.erase(it);
            return result::success();
        }

        [[nodiscard]] result allocate_segment(segment_id id, memory_size size, memory_offset& out_offset) noexcept
        {
            if (size == 0U) { return result::make(result_code::invalid_argument); }
            if (segments_.find(id) != segments_.end()) { return result::make(result_code::already_exists); }

            for (std::size_t i = 0; i < free_extents_.size(); ++i)
            {
                auto& ext = free_extents_[i];
                if (ext.size >= size)
                {
                    out_offset = ext.offset;
                    segments_.emplace(id, segment_descriptor{id, ext.offset, size, 0U});
                    if (ext.size == size)
                    {
                        free_extents_.erase(free_extents_.begin() + static_cast<std::ptrdiff_t>(i));
                    }
                    else
                    {
                        ext.offset += size;
                        ext.size -= size;
                    }
                    return result::success();
                }
            }

            return result::make(result_code::insufficient_space);
        }

        [[nodiscard]] result free_segment(segment_id id) noexcept
        {
            auto it = segments_.find(id);
            if (it == segments_.end()) { return result::make(result_code::not_found); }
            if (it->second.attached != 0U)
            {
                return result::make(result_code::attached_segment);
            }
            free_extents_.push_back(extent{it->second.offset, it->second.size});
            merge_free_extents();
            segments_.erase(it);
            return result::success();
        }

        [[nodiscard]] result attach_segment(package_id pid, segment_id sid) noexcept
        {
            auto* pkg = find_package(pid);
            if (pkg == nullptr) { return result::make(result_code::not_found); }
            auto* seg = find_segment(sid);
            if (seg == nullptr) { return result::make(result_code::not_found); }
            if (pkg->contains(sid)) { return result::make(result_code::duplicate_membership); }
            if (seg->attached != 0U) { return result::make(result_code::invalid_state); }

            auto r = pkg->attach(sid);
            if (r.failed()) { return r; }
            seg->attached = 1U;
            return result::success();
        }

        [[nodiscard]] result detach_segment(package_id pid, segment_id sid) noexcept
        {
            auto* pkg = find_package(pid);
            if (pkg == nullptr) { return result::make(result_code::not_found); }
            auto* seg = find_segment(sid);
            if (seg == nullptr) { return result::make(result_code::not_found); }

            auto r = pkg->detach(sid);
            if (r.failed()) { return r; }
            seg->attached = 0U;
            return result::success();
        }

        [[nodiscard]] std::vector<package_id> package_ids() const
        {
            std::vector<package_id> out{};
            out.reserve(packages_.size());
            for (const auto& kv : packages_) { out.push_back(kv.first); }
            return out;
        }

        [[nodiscard]] std::vector<segment_id> segment_ids() const
        {
            std::vector<segment_id> out{};
            out.reserve(segments_.size());
            for (const auto& kv : segments_) { out.push_back(kv.first); }
            return out;
        }

        [[nodiscard]] std::vector<segment_id> package_segment_ids(package_id id) const
        {
            auto it = packages_.find(id);
            if (it == packages_.end()) { return {}; }
            return it->second.segment_ids();
        }

        struct persisted_segment final
        {
            segment_id id{0};
            memory_offset offset{0};
            memory_size size{0};
            std::uint32_t attached{0};
        };

        struct persisted_package final
        {
            package_id id{0};
            std::vector<segment_id> members{};
        };

        [[nodiscard]] std::vector<persisted_segment> dump_segments() const
        {
            std::vector<persisted_segment> out{};
            out.reserve(segments_.size());
            for (const auto& kv : segments_)
            {
                out.push_back(persisted_segment{kv.second.id, kv.second.offset, kv.second.size, kv.second.attached});
            }
            return out;
        }

        [[nodiscard]] std::vector<persisted_package> dump_packages() const
        {
            std::vector<persisted_package> out{};
            out.reserve(packages_.size());
            for (const auto& kv : packages_)
            {
                out.push_back(persisted_package{kv.second.id(), kv.second.segment_ids()});
            }
            return out;
        }

        // Restore segments/packages from persisted metadata. Recomputes free extents deterministically.
        [[nodiscard]] result restore_from_persisted(const std::vector<persisted_segment>& segs,
                                                   const std::vector<persisted_package>& pkgs) noexcept
        {
            packages_.clear();
            segments_.clear();
            free_extents_.clear();

            // Insert segments and validate non-overlap within [base_offset, base_offset+capacity).
            struct span final { memory_offset off; memory_size sz; };
            std::vector<span> spans{};
            spans.reserve(segs.size());

            for (const auto& s : segs)
            {
                if (s.size == 0U) { return result::make(result_code::invalid_state); }
                if (s.offset < base_offset_) { return result::make(result_code::invalid_state); }
                if (s.offset + s.size > base_offset_ + capacity_) { return result::make(result_code::invalid_state); }
                spans.push_back(span{s.offset, s.size});
                segments_.emplace(s.id, segment_descriptor{s.id, s.offset, s.size, 0U});
            }

            std::sort(spans.begin(), spans.end(), [](const span& a, const span& b) { return a.off < b.off; });
            for (std::size_t i = 1; i < spans.size(); ++i)
            {
                const auto prev_end = spans[i - 1].off + spans[i - 1].sz;
                if (prev_end > spans[i].off) { return result::make(result_code::invalid_state); }
            }

            // Rebuild free extents as the complement of allocated spans.
            memory_offset cursor = base_offset_;
            for (const auto& sp : spans)
            {
                if (cursor < sp.off)
                {
                    free_extents_.push_back(extent{cursor, sp.off - cursor});
                }
                cursor = sp.off + sp.sz;
            }
            const auto end = base_offset_ + capacity_;
            if (cursor < end)
            {
                free_extents_.push_back(extent{cursor, end - cursor});
            }

            // Restore packages and enforce single-package attachment rule via attach_segment.
            for (const auto& p : pkgs)
            {
                (void)create_package(p.id);
                for (const auto sid : p.members)
                {
                    auto rr = attach_segment(p.id, sid);
                    if (rr.failed()) { return result::make(result_code::invalid_state); }
                }
            }

            return result::success();
        }

    private:
        struct extent final
        {
            memory_offset offset{0};
            memory_size size{0};
        };

        void merge_free_extents() noexcept
        {
            std::sort(free_extents_.begin(), free_extents_.end(),
                [](const extent& a, const extent& b) { return a.offset < b.offset; });

            std::vector<extent> merged{};
            for (const auto& ext : free_extents_)
            {
                if (merged.empty()) { merged.push_back(ext); continue; }
                auto& back = merged.back();
                if (back.offset + back.size == ext.offset)
                {
                    back.size += ext.size;
                }
                else
                {
                    merged.push_back(ext);
                }
            }
            free_extents_ = std::move(merged);
        }

        segmentor_id id_{0};
        memory_offset base_offset_{0};
        memory_size capacity_{0};
        std::unordered_map<package_id, SegmentsPackage> packages_{};
        std::unordered_map<segment_id, segment_descriptor> segments_{};
        std::vector<extent> free_extents_{};
    };
}
