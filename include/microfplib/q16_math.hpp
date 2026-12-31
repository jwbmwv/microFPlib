// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_Q16_MATH_HPP
#define MICROFPLIB_Q16_MATH_HPP
#include "binary_fixed.hpp"
namespace microfplib
{
namespace detail
{
// atan(2^-i) and pi in radians with 32 fractional bits.
inline constexpr std::int64_t angles[] = {
    3373259426LL, 1991351318, 1052175346, 534100635, 268086748, 134174063, 67103403, 33553749,
    16777131,     8388597,    4194303,    2097152,   1048576,   524288,    262144,   131072,
    65536,        32768,      16384,      8192,      4096,      2048,      1024,     512,
    256,          128,        64,         32,        16,        8,         4,        2};
inline constexpr std::int64_t pi32 = 13493037705LL;
/// @param x Count with 32 fractional bits and magnitude below four units.
constexpr q16_16 reduce(std::int64_t x) noexcept
{
    return q16_16::from_raw(static_cast<std::int32_t>((x + 32768) >> 16));
}
/// Rotate a vector by an angle or recover the angle of a vector.
/// @tparam Vectoring True to drive y to zero.
/// @param[in,out] x Horizontal component.
/// @param[in,out] y Vertical component.
/// @param[in,out] z Residual angle in radians with 32 fractional bits.
template<bool Vectoring>
constexpr void cordic(std::int64_t& x, std::int64_t& y, std::int64_t& z) noexcept
{
    for (int i = 0; i < 32; ++i)
    {
        const auto dx = y >> i;
        const auto dy = x >> i;
        if (Vectoring ? y < 0 : z >= 0)
        {
            x -= dx;
            y += dy;
            z -= angles[i];
        }
        else
        {
            x += dx;
            y -= dy;
            z += angles[i];
        }
    }
}
}  // namespace detail
/// @param angle Angle in radians.
/// @param[out] sine Sine of the angle.
/// @param[out] cosine Cosine of the angle.
constexpr void sincos(q16_16 angle, q16_16& sine, q16_16& cosine) noexcept
{
    std::int64_t z = (std::int64_t{angle.raw_value()} * 65536) % 26986075409LL;
    if (z > detail::pi32)
    {
        z -= 26986075409LL;
    }
    if (z < -detail::pi32)
    {
        z += 26986075409LL;
    }
    std::int64_t x = 2608131496LL;
    std::int64_t y = 0;  // Reciprocal CORDIC gain in Q32.
    if (z > detail::pi32 / 2)
    {
        z -= detail::pi32;
        x = -x;
    }
    if (z < -detail::pi32 / 2)
    {
        z += detail::pi32;
        x = -x;
    }
    detail::cordic<false>(x, y, z);
    sine   = detail::reduce(y);
    cosine = detail::reduce(x);
}
/// @param angle Angle in radians.
constexpr q16_16 sin(q16_16 angle) noexcept
{
    q16_16 s;
    q16_16 c;
    sincos(angle, s, c);
    return s;
}
/// @param angle Angle in radians.
constexpr q16_16 cos(q16_16 angle) noexcept
{
    q16_16 s;
    q16_16 c;
    sincos(angle, s, c);
    return c;
}
/// Return the principal angle in radians, zero at the origin.
/// @param y Vertical component.
/// @param x Horizontal component.
constexpr q16_16 atan2(q16_16 y, q16_16 x) noexcept
{
    if ((x.raw_value() == 0) && (y.raw_value() == 0))
    {
        return {};
    }
    std::int64_t a = std::int64_t{x.raw_value()} << 28;
    std::int64_t b = std::int64_t{y.raw_value()} << 28;
    std::int64_t z = 0;
    if (a < 0)
    {
        z = b < 0 ? -detail::pi32 : detail::pi32;
        a = -a;
        b = -b;
    }
    detail::cordic<true>(a, b, z);
    return detail::reduce(z);
}
/// @param x Exponent. Results saturate and truncate to Q16.16 precision.
constexpr q16_16 exp2(q16_16 x) noexcept
{
    // Q30 factors 2^(2^-i), i=1..16.
    constexpr std::uint32_t factors[] = {1518500250, 1276901417, 1170923762, 1121280436, 1097253708, 1085434106,
                                         1079572136, 1076653033, 1075196443, 1074468888, 1074105294, 1073923544,
                                         1073832680, 1073787251, 1073764537, 1073753181};
    const auto              n         = x.raw_value() >> 16;
    if (n >= 15)
    {
        return q16_16::from_raw(INT32_MAX);
    }
    if (n < -16)
    {
        return {};
    }
    std::uint64_t value = 1ULL << 30;
    for (int i = 0; i < 16; ++i)
    {
        if ((x.raw_value() & (32768 >> i)) != 0)
        {
            value = (value * factors[i]) >> 30;
        }
    }
    return q16_16::from_raw(static_cast<std::int32_t>(value >> (14 - n)));
}
/// @param x Positive argument. Nonpositive inputs return the lower endpoint.
constexpr q16_16 log2(q16_16 x) noexcept
{
    if (x.raw_value() <= 0)
    {
        return q16_16::from_raw(INT32_MIN);
    }
    const auto    raw      = static_cast<std::uint32_t>(x.raw_value());
    const int     exponent = std::bit_width(raw) - 1;
    std::uint64_t value    = std::uint64_t{raw} << (31 - exponent);
    int           result   = (exponent - 16) * 65536;
    // Repeated squaring extracts one binary logarithm digit per step.
    for (int bit = 32768; bit != 0; bit >>= 1)
    {
        value = (value * value) >> 31;
        if (value >= 1ULL << 32)
        {
            value >>= 1;
            result += bit;
        }
    }
    return q16_16::from_raw(result);
}
}  // namespace microfplib
#endif
