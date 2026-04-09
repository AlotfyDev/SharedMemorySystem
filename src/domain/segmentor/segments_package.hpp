#pragma once
#include "ids.hpp"
#include "result.hpp"
#include <unordered_set>
#include <vector>

namespace ipc::physical_core
{
    class SegmentsPackage final
    {
    public:
        explicit SegmentsPackage(package_id id) noexcept : id_(id) {}

        [[nodiscard]] package_id id() const noexcept { return id_; }
        [[nodiscard]] bool empty() const noexcept { return segment_ids_.empty(); }
        [[nodiscard]] std::size_t membership_count() const noexcept { return segment_ids_.size(); }
        [[nodiscard]] bool contains(segment_id id) const noexcept { return segment_ids_.find(id) != segment_ids_.end(); }
        [[nodiscard]] std::vector<segment_id> segment_ids() const
        {
            std::vector<segment_id> out{};
            out.reserve(segment_ids_.size());
            for (const auto id : segment_ids_) { out.push_back(id); }
            return out;
        }

        [[nodiscard]] result attach(segment_id id) noexcept
        {
            const auto [_, inserted] = segment_ids_.insert(id);
            if (!inserted)
            {
                return result::make(result_code::duplicate_membership);
            }
            return result::success();
        }

        [[nodiscard]] result detach(segment_id id) noexcept
        {
            const auto erased = segment_ids_.erase(id);
            if (erased == 0U)
            {
                return result::make(result_code::not_found);
            }
            return result::success();
        }

    private:
        package_id id_{0};
        std::unordered_set<segment_id> segment_ids_{};
    };
}
