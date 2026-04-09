#pragma once

#include "administrative_interface.hpp"
#include "Composed_Interface/composed_interface.hpp"
#include "managerial_interface.hpp"
#include "query_interface.hpp"
#include "binding_context.hpp"

namespace ipc::system_actor
{
    // In-process System Actor.
    // Owns orchestration logic for external consumers (FFIs) and delegates to physical core.
    class system_actor final
    {
    public:
        explicit system_actor(ipc::physical_core::CentralAdmin& root) noexcept
            : ctx_(root),
              admin_(ctx_),
              mgr_(ctx_),
              qry_(ctx_),
              cmp_(admin_, mgr_, qry_)
        {
        }

        [[nodiscard]] administrative_interface& administrative() noexcept { return admin_; }
        [[nodiscard]] managerial_interface& managerial() noexcept { return mgr_; }
        [[nodiscard]] query_interface& query() noexcept { return qry_; }
        [[nodiscard]] composed_interface& composed() noexcept { return cmp_; }

    private:
        binding_context ctx_;
        administrative_interface admin_;
        managerial_interface mgr_;
        query_interface qry_;
        composed_interface cmp_;
    };
}
