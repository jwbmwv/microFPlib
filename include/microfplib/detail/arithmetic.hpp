// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_DETAIL_ARITHMETIC_HPP
#define MICROFPLIB_DETAIL_ARITHMETIC_HPP
#include <cstdint>
#include <limits>
#include <type_traits>
#include <compare>
#include <bit>
namespace microfplib
{
enum class rounding
{
    toward_zero,
    toward_negative_infinity,
    toward_positive_infinity,
    nearest
};
using binary_rounding = rounding;
namespace detail
{
using word = std::uint64_t;
struct wide
{
    word           high, low;
    constexpr auto operator<=>(const wide&) const = default;
};
/// Exact unsigned product using four half-word products.
/// @param a Multiplicand.
/// @param b Multiplier.
constexpr wide multiply(word a, word b) noexcept
{
    constexpr word mask  = 0xffffffff;
    const auto     low   = (a & mask) * (b & mask);
    const auto     mid   = (a >> 32) * (b & mask) + (low >> 32);
    const auto     carry = (mid & mask) + (a & mask) * (b >> 32);
    return {(a >> 32) * (b >> 32) + (mid >> 32) + (carry >> 32), (carry << 32) | (low & mask)};
}
/// @tparam R Integer representation.
/// @param x Signed or unsigned count, including the minimum.
template<class R>
constexpr word magnitude(R x) noexcept
{
    // Promote narrow signed counts before widening to preserve their sign.
    const auto u = static_cast<word>(+x);
    return x < 0 ? 0 - u : u;
}
/// @tparam R Destination representation.
/// @param n Unsigned magnitude.
/// @param negative Whether to negate before clamping.
template<class R>
constexpr R narrow(word n, bool negative) noexcept
{
    constexpr auto hi = std::numeric_limits<R>::max();
    constexpr auto lo = std::numeric_limits<R>::min();
    if (negative)
    {
        if constexpr (std::is_unsigned_v<R>)
        {
            return 0;
        }
        else
        {
            return n >= magnitude(lo) ? lo : static_cast<R>(-static_cast<R>(n));
        }
    }
    return n > static_cast<word>(hi) ? hi : static_cast<R>(n);
}
/// @param q Truncated quotient.
/// @param r Remainder below d.
/// @param d Positive divisor.
/// @param neg Sign of the exact result.
/// @param mode Rounding direction.
constexpr word rounded(word q, word r, word d, bool neg, rounding mode) noexcept
{
    const bool up = (r != 0U) &&
                    ((mode == rounding::nearest && r >= d - r) || (mode == rounding::toward_negative_infinity && neg) ||
                     (mode == rounding::toward_positive_infinity && !neg));
    return q + static_cast<word>(up && q != UINT64_MAX);
}
/// Divide a double word and clamp to one word. Zero divisors return the upper bound.
/// @param n Dividend.
/// @param d Divisor.
/// @param neg Sign for directed rounding.
/// @param mode Rounding direction.
constexpr word divide(wide n, word d, bool neg, rounding mode) noexcept
{
    if (n.high >= d)
    {
        return UINT64_MAX;
    }
    if (n.high == 0U)
    {
        return rounded(n.low / d, n.low % d, d, neg, mode);
    }
    if (std::has_single_bit(d))
    {
        const auto shift = std::countr_zero(d);
        return rounded((n.high << (64 - shift)) | (n.low >> shift), n.low & (d - 1), d, neg, mode);
    }
    // At each step the previous remainder is below d. Retain the carry
    // explicitly for divisors above 2^63.
    for (int i = 0; i < 64; ++i)
    {
        const bool carry = (n.high >> 63) != 0U;
        n.high           = (n.high << 1) | (n.low >> 63);
        n.low <<= 1;
        if (carry || n.high >= d)
        {
            n.high -= d;
            ++n.low;
        }
    }
    return rounded(n.low, n.high, d, neg, mode);
}
/// @tparam R Destination integer.
/// @param a Unsigned multiplicand.
/// @param b Unsigned multiplier.
/// @param d Divisor, zero selects a saturation endpoint.
/// @param neg Result sign.
/// @param mode Rounding direction.
template<class R>
constexpr R scaled(word a, word b, word d, bool neg, rounding mode = rounding::toward_zero) noexcept
{
    return narrow<R>(divide(multiply(a, b), d, neg, mode), neg);
}
}  // namespace detail
}  // namespace microfplib
#endif
