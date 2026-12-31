// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_ACCUMULATOR_HPP
#define MICROFPLIB_ACCUMULATOR_HPP
#include "detail/extended.hpp"
#include <span>
namespace microfplib
{
/// Portable 128-bit accumulator for products with a common pair of scales.
/// @tparam A Left format.
/// @tparam B Right format.
template<class A, class B = A>
class wide_accumulator
{
    detail::signed_count sum_{};
    bool                 overflow_{};

public:
    /// @param a Left factor.
    /// @param b Right factor.
    /// @param subtract Negate the product before adding.
    /// @return False on overflow, leaving the previous sum intact.
    [[nodiscard]] constexpr bool try_mac(A a, B b, bool subtract = false) noexcept
    {
        auto term = detail::product(a.raw_value(), b.raw_value());
        term.neg ^= subtract;
        const auto     next = detail::combine(sum_, term);
        constexpr bool signed_sum =
            std::is_signed_v<typename A::storage_type> || std::is_signed_v<typename B::storage_type>;
        constexpr detail::word top = detail::word{1} << 63;
        const auto             n   = next.mag;
        if (n.high != 0 || (signed_sum && (n.mid > top || (n.mid == top && (!next.neg || n.low != 0)))) ||
            (!signed_sum && next.neg && n != detail::triple{}))
        {
            overflow_ = true;
            return false;
        }
        sum_ = next;
        return true;
    }
    /// @param x Sample whose square is added.
    constexpr bool try_square(A x) noexcept
        requires std::is_same_v<A, B>
    {
        return try_mac(x, x);
    }
    /// @tparam D Destination format.
    /// @param mode Final rounding direction.
    template<class D = A>
    constexpr D value(rounding mode = rounding::toward_zero) const noexcept
    {
        auto n = sum_;
        n.mag  = detail::times({n.mag.mid, n.mag.low}, D::scale);
        return detail::result<D>(n, detail::multiply(A::scale, B::scale), mode);
    }
    /// Report any failed update since reset.
    constexpr bool overflowed() const noexcept { return overflow_; }
    /// Clear the sum and error flag.
    constexpr void reset() noexcept
    {
        sum_      = {};
        overflow_ = false;
    }
};
/// @tparam T Input scalar. Use 128 bits for 64-bit storage.
/// @tparam B Right factor, which may have a different scale.
template<class T, class B = T>
class accumulator : public wide_accumulator<T, B>
{
};
/// @tparam T Common format using a native 64-bit register.
template<class T>
    requires(sizeof(typename T::storage_type) <= 4)
class accumulator<T, T>
{
    using rep      = typename T::storage_type;
    using sum_type = std::conditional_t<std::is_signed_v<rep>, std::int64_t, std::uint64_t>;
    sum_type sum_{};
    bool     overflow_{};

public:
    /// Add a product without rounding. Overflow leaves the register unchanged.
    /// @param a Multiplicand.
    /// @param b Multiplier.
    [[nodiscard]] constexpr bool try_mac(T a, T b) noexcept
    {
        using product_type = std::conditional_t<(sizeof(rep) <= 2 && std::is_signed_v<rep>), std::int32_t, sum_type>;
        const auto p       = static_cast<product_type>(a.raw_value()) * b.raw_value();
        if (p > 0 && sum_ > std::numeric_limits<sum_type>::max() - p)
        {
            overflow_ = true;
            return false;
        }
        if constexpr (std::is_signed_v<rep>)
        {
            if (p < 0 && sum_ < INT64_MIN - p)
            {
                overflow_ = true;
                return false;
            }
        }
        sum_ += p;
        return true;
    }
    /// @tparam D Output format.
    /// @param mode Final rounding direction before saturation.
    template<class D = T>
    [[nodiscard]] constexpr D value(rounding mode = rounding::toward_zero) const noexcept
    {
        const auto n = detail::magnitude(sum_);
        if constexpr (!std::is_same_v<T, D>)
        {
            return detail::result<D>(detail::product(sum_, D::scale), detail::multiply(T::scale, T::scale), mode);
        }
        else
        {
            return T::from_raw(
                detail::narrow<rep>(detail::rounded(n / T::scale, n % T::scale, T::scale, sum_ < 0, mode), sum_ < 0));
        }
    }
    /// @param x Sample whose square is added.
    constexpr bool try_square(T x) noexcept { return try_mac(x, x); }
    /// Report any failed update since reset.
    constexpr bool overflowed() const noexcept { return overflow_; }
    /// Discard all accumulated products and clear the overflow flag.
    constexpr void reset() noexcept
    {
        sum_      = 0;
        overflow_ = false;
    }
};
}  // namespace microfplib
#endif
