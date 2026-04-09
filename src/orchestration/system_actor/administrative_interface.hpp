#pragma once
#include "binding_context.hpp"
#include "file_backing_policy.hpp"

namespace ipc::system_actor
{
    class administrative_interface final
    {
    public:
        explicit administrative_interface(binding_context& ctx) noexcept : ctx_(ctx) {}

        [[nodiscard]] binding_context& context() noexcept { return ctx_; }

        // NOTE: The actor is allowed to apply orchestration defaults.
        // Today: configure a default runtime capacity so open() can succeed without exposing
        // a separate ABI surface just for capacity.
        [[nodiscard]] actor_result create_mapper(std::uint64_t id) noexcept
        {
            auto r = ctx_.root().create_mapper(id);
            if (r.failed()) { return ctx_.translate(r); }

            auto* mapper = ctx_.resolve_mapper(id);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }

            constexpr std::uint64_t k_default_runtime_capacity = 4096U;
            const auto cap_r = mapper->configure_runtime_capacity(k_default_runtime_capacity);
            if (cap_r.failed()) { return ctx_.translate(cap_r); }

            return actor_result::success();
        }

        [[nodiscard]] actor_result open_mapper(std::uint64_t id) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(id);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }

            auto r = mapper->open();
            if (r.failed() && r.code == ipc::physical_core::result_code::invalid_argument)
            {
                // Best-effort: if runtime capacity wasn't configured, apply the actor default and retry.
                constexpr std::uint64_t k_default_runtime_capacity = 4096U;
                const auto cap_r = mapper->configure_runtime_capacity(k_default_runtime_capacity);
                if (cap_r.failed()) { return ctx_.translate(cap_r); }
                r = mapper->open();
            }

            return ctx_.translate(r);
        }

        [[nodiscard]] actor_result close_mapper(std::uint64_t id) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(id);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }
            auto r = mapper->close();
            return ctx_.translate(r);
        }

        [[nodiscard]] actor_result delete_mapper(std::uint64_t id) noexcept
        {
            auto r = ctx_.root().delete_mapper(id);
            return ctx_.translate(r);
        }

        // System-actor level configuration surface: choose mapper backing mode.
        // Note: This only configures the backing policy. Runtime capacity may still need configuration upstream.
        [[nodiscard]] actor_result configure_mapper_backing_mode(std::uint64_t id, std::uint32_t mode) noexcept
        {
            auto* mapper = ctx_.resolve_mapper(id);
            if (mapper == nullptr) { return actor_result::make(actor_result_code::not_found); }

            ipc::physical_core::file_backing_policy policy{};
            switch (mode)
            {
                case 0U: policy.mode = ipc::physical_core::backing_mode::none; break;
                case 1U: policy.mode = ipc::physical_core::backing_mode::memory_only; break;
                case 2U:
                    policy.mode = ipc::physical_core::backing_mode::file_backed;
                    policy.path = ctx_.ensure_default_backing_path(id);
                    policy.create_if_missing = 1U;
                    policy.require_persistence = 0U;
                    break;
                default: return actor_result::make(actor_result_code::invalid_argument);
            }

            auto r = mapper->configure_backing_policy(policy);
            return ctx_.translate(r);
        }

    private:
        binding_context& ctx_;
    };
}
