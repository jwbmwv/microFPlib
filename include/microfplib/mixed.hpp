// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_MIXED_HPP
#define MICROFPLIB_MIXED_HPP
#include "limits.hpp"
namespace microfplib
{
namespace detail
{
/// @tparam D Destination format.
/// @tparam A Left format.
/// @tparam B Right format.
/// @param a First value.
/// @param b Second value.
/// @param subtract Negate the second value.
/// @param mode Final rounding direction.
template<fixed_point D, fixed_point A, fixed_point B>
constexpr D sum_as(A a, B b, bool subtract, rounding mode) noexcept
{
    auto y = product(b.raw_value(), A::scale);
    y.neg ^= subtract;
    auto       n    = combine(product(a.raw_value(), B::scale), y);
    const auto high = n.mag.high;
    n.mag           = times({n.mag.mid, n.mag.low}, D::scale);
    if (high != 0)
    {
        if (UINT64_MAX - n.mag.high < static_cast<word>(D::scale))
        {
            return D::from_raw(narrow<typename D::storage_type>(UINT64_MAX, n.neg));
        }
        n.mag.high += D::scale;
    }
    return result<D>(n, multiply(A::scale, B::scale), mode);
}
}  // namespace detail
/// Saturating add with one final rounding step.
/// @tparam D Destination format.
/// @tparam A Left format.
/// @tparam B Right format.
/// @param a Left operand.
/// @param b Right operand.
/// @param mode Rounding direction.
template<fixed_point D, fixed_point A, fixed_point B>
constexpr D add_as(A a, B b, rounding mode = rounding::toward_zero) noexcept
{
    return detail::sum_as<D>(a, b, false, mode);
}
/// Saturating subtract with one final rounding step.
/// @tparam D Destination format.
/// @tparam A Left format.
/// @tparam B Right format.
/// @param a Left operand.
/// @param b Right operand.
/// @param mode Rounding direction.
template<fixed_point D, fixed_point A, fixed_point B>
constexpr D subtract_as(A a, B b, rounding mode = rounding::toward_zero) noexcept
{
    return detail::sum_as<D>(a, b, true, mode);
}
/// Saturating multiply with one final rounding step.
/// @tparam D Destination format.
/// @tparam A Left format.
/// @tparam B Right format.
/// @param a Left operand.
/// @param b Right operand.
/// @param mode Rounding direction.
template<fixed_point D, fixed_point A, fixed_point B>
constexpr D multiply_as(A a, B b, rounding mode = rounding::toward_zero) noexcept
{
    return detail::result<D>(detail::product(a.raw_value(), b.raw_value(), D::scale),
                             detail::multiply(A::scale, B::scale), mode);
}
/// Saturating divide with one final rounding step.
/// @tparam D Destination format.
/// @tparam A Left format.
/// @tparam B Right format.
/// @param a Left operand.
/// @param b Right operand.
/// @param mode Rounding direction.
template<fixed_point D, fixed_point A, fixed_point B>
constexpr D divide_as(A a, B b, rounding mode = rounding::toward_zero) noexcept
{
    auto n = detail::product(a.raw_value(), B::scale, D::scale);
    n.neg ^= b.raw_value() < 0;
    return detail::result<D>(n, detail::multiply(A::scale, detail::magnitude(b.raw_value())), mode);
}
/// @tparam T Scalar format.
/// @param a Multiplicand.
/// @param b Multiplier.
/// @param c Addend, included before rounding or saturation.
/// @param mode Rounding direction.
template<fixed_point T>
constexpr T fma(T a, T b, T c, rounding mode = rounding::toward_zero) noexcept
{
    return detail::result<T>(
        detail::combine(detail::product(a.raw_value(), b.raw_value()), detail::product(c.raw_value(), T::scale)),
        {0, T::scale}, mode);
}
/// @tparam D Destination format.
/// @tparam A Left format.
/// @tparam B Right format.
/// @param a Left samples.
/// @param b Right samples of equal length.
/// @param[out] out Result, unchanged on mismatch or 128-bit overflow.
/// @param mode Final rounding direction.
template<fixed_point D, fixed_point A, fixed_point B>
constexpr bool dot_as(std::span<const A> a, std::span<const B> b, D& out,
                      rounding mode = rounding::toward_zero) noexcept
{
    if (a.size() != b.size())
    {
        return false;
    }
    wide_accumulator<A, B> acc;
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        if (!acc.try_mac(a[i], b[i]))
        {
            return false;
        }
    }
    out = acc.template value<D>(mode);
    return true;
}
}  // namespace microfplib
#endif
