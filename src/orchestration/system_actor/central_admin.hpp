#pragma once
#include "file_mapper.hpp"
#include <memory>
#include <unordered_map>
#include <vector>

namespace ipc::physical_core
{
    class CentralAdmin final
    {
    public:
        [[nodiscard]] result create_mapper(mapper_id id) noexcept
        {
            if (mappers_.find(id) != mappers_.end()) return result::make(result_code::already_exists);
            mappers_.emplace(id, std::make_unique<FileMapper>(id));
            return result::success();
        }

        [[nodiscard]] result delete_mapper(mapper_id id) noexcept
        {
            auto it = mappers_.find(id);
            if (it == mappers_.end()) return result::make(result_code::not_found);
            if (!it->second->deletion_ready()) return result::make(result_code::blocked_by_children);
            mappers_.erase(it);
            return result::success();
        }

        [[nodiscard]] FileMapper* find_mapper(mapper_id id) noexcept
        {
            auto it = mappers_.find(id);
            return it == mappers_.end() ? nullptr : it->second.get();
        }

        [[nodiscard]] std::vector<mapper_id> mapper_ids() const
        {
            std::vector<mapper_id> out{};
            out.reserve(mappers_.size());
            for (const auto& kv : mappers_) { out.push_back(kv.first); }
            return out;
        }

    private:
        std::unordered_map<mapper_id, std::unique_ptr<FileMapper>> mappers_{};
    };
}
