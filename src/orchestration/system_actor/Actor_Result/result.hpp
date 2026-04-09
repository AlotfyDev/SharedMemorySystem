#pragma once
#include <string>
#include <utility>
#include "actor_result.hpp"

namespace ipc::system_actor
{
    template <typename T>
    class Result
    {
    public:
        // Success constructor
        static Result Success(T value) noexcept(std::is_nothrow_move_constructible_v<T>)
        {
            Result r;
            r.success_ = true;
            new (&r.value_) T(std::move(value));
            return r;
        }

        // Error constructor
        static Result Error(actor_result_code code) noexcept
        {
            Result r;
            r.success_ = false;
            r.error_code_ = code;
            return r;
        }

        // Check if successful
        [[nodiscard]] bool is_success() const noexcept
        {
            return success_;
        }

        // Check if error
        [[nodiscard]] bool is_error() const noexcept
        {
            return !success_;
        }

        // Get value (only call if is_success())
        [[nodiscard]] T& value() noexcept
        {
            return value_;
        }

        [[nodiscard]] const T& value() const noexcept
        {
            return value_;
        }

        // Get error code (only call if is_error())
        [[nodiscard]] actor_result_code error_code() const noexcept
        {
            return error_code_;
        }

    private:
        bool success_;
        actor_result_code error_code_;
        union {
            T value_;
        };

        Result() = default;
    };

    // Specialization for void
    template <>
    class Result<void>
    {
    public:
        static Result Success() noexcept
        {
            return Result(true);
        }

        static Result Error(actor_result_code code) noexcept
        {
            return Result(false, code);
        }

        [[nodiscard]] bool is_success() const noexcept
        {
            return success_;
        }

        [[nodiscard]] bool is_error() const noexcept
        {
            return !success_;
        }

        [[nodiscard]] actor_result_code error_code() const noexcept
        {
            return error_code_;
        }

    private:
        bool success_;
        actor_result_code error_code_;

        Result(bool success, actor_result_code code = actor_result_code::ok) noexcept
            : success_(success), error_code_(code) {}
    };
}