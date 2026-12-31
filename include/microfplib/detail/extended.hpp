// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_DETAIL_EXTENDED_HPP
#define MICROFPLIB_DETAIL_EXTENDED_HPP
#include "arithmetic.hpp"
namespace microfplib::detail
{
/// Three limbs hold two raw factors and one destination scale.
struct triple
{
    word           high{}, mid{}, low{};
    constexpr auto operator<=>(const triple&) const = default;
};
/// @param a Double-word multiplicand.
/// @param b Single-word factor.
constexpr triple times(wide a, word b) noexcept
{
    const auto l = multiply(a.low, b);
    const auto h = multiply(a.high, b);
    const auto m = h.low + l.high;
    return {h.high + static_cast<word>(m < h.low), m, l.low};
}
/// @param a Minuend.
/// @param b Subtrahend, no larger than a.
constexpr triple difference(triple a, triple b) noexcept
{
    const auto borrow = a.low < b.low;
    return {a.high - b.high - static_cast<word>(a.mid < b.mid || (a.mid == b.mid && borrow)),
            a.mid - b.mid - static_cast<word>(borrow), a.low - b.low};
}
struct signed_count
{
    triple mag{};
    bool   neg{};
};
/// @param a First signed count.
/// @param b Second signed count. The magnitude sum must fit three limbs.
constexpr signed_count combine(signed_count a, signed_count b) noexcept
{
    if (a.neg != b.neg)
    {
        if (a.mag < b.mag)
        {
            return {difference(b.mag, a.mag), b.neg};
        }
        return {difference(a.mag, b.mag), a.neg};
    }
    auto& n = a.mag;
    n.low += b.mag.low;
    const auto carry = n.low < b.mag.low;
    n.mid += b.mag.mid;
    n.high += b.mag.high + static_cast<word>(n.mid < b.mag.mid);
    n.mid += static_cast<word>(carry);
    n.high += static_cast<word>(carry && n.mid == 0);
    return a;
}
/// @tparam A Left integer.
/// @tparam B Right integer.
/// @param a Multiplicand.
/// @param b Multiplier.
/// @param scale Additional unsigned factor.
template<class A, class B>
constexpr signed_count product(A a, B b, word scale = 1) noexcept
{
    return {times(multiply(magnitude(a), magnitude(b)), scale), (a < 0) != (b < 0)};
}
/// @param n Signed dividend.
/// @param d Unsigned divisor, zero selects saturation.
/// @param mode Rounding direction.
/// @param[out] overflow True when the rounded magnitude exceeds a word.
constexpr word quotient(signed_count n, wide d, rounding mode, bool& overflow) noexcept
{
    const auto x = n.mag;
    overflow     = x.high > d.high || (x.high == d.high && x.mid >= d.low);
    if (overflow)
    {
        return UINT64_MAX;
    }
    if (d.high == 0 && x.mid == 0)
    {
        const auto q = x.low / d.low;
        return rounded(q, x.low % d.low, d.low, n.neg, mode);
    }
    // Trial products avoid target-specific double-width division instructions.
    word q = 0;
    for (word bit = word{1} << 63; bit != 0; bit >>= 1)
    {
        if (times(d, q | bit) <= x)
        {
            q |= bit;
        }
    }
    const auto r  = difference(x, times(d, q));
    const bool up = r != triple{} && ((mode == rounding::nearest && r >= difference({0, d.high, d.low}, r)) ||
                                      (mode == rounding::toward_negative_infinity && n.neg) ||
                                      (mode == rounding::toward_positive_infinity && !n.neg));
    overflow      = up && q == UINT64_MAX;
    return overflow ? q : q + static_cast<word>(up);
}
/// @tparam T Destination format.
/// @param n Signed numerator in destination counts.
/// @param d Positive denominator, or zero for saturation.
/// @param mode Final rounding direction.
/// @param[out] out Saturated result.
/// @return Whether the rounded value was representable.
template<class T>
constexpr bool convert(signed_count n, wide d, rounding mode, T& out) noexcept
{
    using R             = typename T::storage_type;
    bool       overflow = false;
    const auto q        = quotient(n, d, mode, overflow);
    out                 = T::from_raw(narrow<R>(q, n.neg));
    return !overflow && q <= magnitude(n.neg ? std::numeric_limits<R>::min() : std::numeric_limits<R>::max());
}
/// @tparam T Destination format.
/// @param n Signed scaled numerator.
/// @param d Positive denominator or zero for saturation.
/// @param mode Final rounding direction.
template<class T>
constexpr T result(signed_count n, wide d, rounding mode) noexcept
{
    T out{};
    convert(n, d, mode, out);
    return out;
}
}  // namespace microfplib::detail
#endif
