// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file fixed_ops.hpp
/// @brief Additional operations for fixed-point numbers.
/// @details Provides rounding modes and other utility functions for fixed-point arithmetic.

#pragma once

#ifndef MICROFPLIB_FIXED_OPS_HPP
#define MICROFPLIB_FIXED_OPS_HPP

#include "math.hpp"
#include "constants.hpp"
#include "mixed.hpp"
#include "fixed_traits.hpp"
#include <cstdint>
#include <numbers>

namespace microfplib
{

// ==================== Mathematical Constants ====================

/// @brief Mathematical constant: pi
template<typename T>
struct constants
{
    static constexpr double pi    = std::numbers::pi;
    static constexpr double e     = std::numbers::e;
    static constexpr double pi_2  = 1.57079632679489661923;  // pi/2
    static constexpr double pi_4  = 0.78539816339744830962;  // pi/4
    static constexpr double sqrt2 = std::numbers::sqrt2;
    static constexpr double sqrt3 = std::numbers::sqrt3;
};

// ==================== Rounding and Basic Operations ====================

/// @brief Rounding modes for fixed-point numbers.
enum class RoundingMode
{
    Floor,
    Ceil,
    Nearest
};

/// @brief Round a fixed-point number.
/// @tparam T Fixed-point type.
/// @param value Fixed-point value to round.
/// @param mode Rounding mode.
/// @return Rounded fixed-point value.
template<typename T>
constexpr T round(const T& value, RoundingMode mode) noexcept
{
    if (mode == RoundingMode::Floor)
    {
        return floor(value);
    }
    if (mode == RoundingMode::Ceil)
    {
        return ceil(value);
    }
    return round(value, rounding::nearest);
}
namespace detail
{
using working              = binary_fixed<std::int64_t, 32>;
inline constexpr auto ln2  = constant<working>("0.6931471805599453094172321");
inline constexpr auto ln10 = constant<working>("2.302585092994045684017991");
inline constexpr auto unit = working::from_raw(INT64_C(1) << 32);
inline constexpr auto turn = working::from_raw(26986075409LL);
/// @tparam T Source format.
/// @param x Scalar to convert to the internal Q32.32 format.
template<fixed_point T>
constexpr working work(T x) noexcept
{
    return working::from_fixed(x, rounding::nearest);
}
/// @tparam T Destination format.
/// @param x Q32.32 estimate.
template<fixed_point T>
constexpr T finish(working x) noexcept
{
    return T::from_fixed(x, rounding::nearest);
}
/// @tparam T Source format.
/// @param angle Radians, reduced before conversion to the working format.
template<fixed_point T>
constexpr working phase(T angle) noexcept
{
    // Reduce the raw numerator modulo the period in units of scale * 2^32.
    const auto period   = multiply(T::scale, turn.raw_value());
    auto       n        = product(angle.raw_value(), working::scale);
    bool       overflow = false;
    const auto cycles   = quotient(n, period, rounding::toward_zero, overflow);
    n.mag               = difference(n.mag, times(period, cycles));
    auto z              = result<working>(n, {0, T::scale}, rounding::nearest);
    if (z > pi_v<working>)
    {
        z -= turn;
    }
    if (z < -pi_v<working>)
    {
        z += turn;
    }
    return z;
}
/// @param z Reduced angle in radians.
/// @param[out] sine Q32.32 sine.
/// @param[out] cosine Q32.32 cosine.
constexpr void rotate(working z, working& sine, working& cosine) noexcept
{
    std::int64_t x     = 2608131496LL;
    std::int64_t y     = 0;
    auto         angle = z.raw_value();
    if (angle > pi32 / 2)
    {
        angle -= pi32;
        x = -x;
    }
    else if (angle < -pi32 / 2)
    {
        angle += pi32;
        x = -x;
    }
    cordic<false>(x, y, angle);
    sine   = working::from_raw(y);
    cosine = working::from_raw(x);
}
/// @param y Signed vertical coordinate with up to 60 magnitude bits.
/// @param x Signed horizontal coordinate with up to 60 magnitude bits.
constexpr working direction(std::int64_t y, std::int64_t x) noexcept
{
    if (y == 0)
    {
        return x < 0 ? pi_v<working> : working{};
    }
    std::int64_t z = 0;
    if (x < 0)
    {
        z = y < 0 ? -pi32 : pi32;
        x = -x;
        y = -y;
    }
    cordic<true>(x, y, z);
    return working::from_raw(z);
}
/// @param n Nonzero count.
constexpr working binary_log(word n) noexcept
{
    const int exponent = std::numeric_limits<word>::digits - std::countl_zero(n) - 1;
    auto      v        = exponent > 31 ? n >> (exponent - 31) : n << (31 - exponent);
    auto      raw      = static_cast<std::int64_t>(exponent) * unit.raw_value();
    for (word bit = word{1} << 31; bit != 0; bit >>= 1)
    {
        v = (v * v) >> 31;
        if (v >= (word{1} << 32))
        {
            v >>= 1;
            raw += static_cast<std::int64_t>(bit);
        }
    }
    return working::from_raw(raw);
}
/// @tparam T Source format.
/// @param x Positive argument.
template<fixed_point T>
constexpr working logarithm(T x) noexcept
{
    return binary_log(x.raw_value()) - binary_log(T::scale);
}
/// @tparam T Destination format.
/// @param x Base-two exponent in Q32.32.
template<fixed_point T>
constexpr T exponential(working x) noexcept
{
    using R             = typename T::storage_type;
    const auto exponent = x.raw_value() >> 32;
    if (exponent >= 64)
    {
        return std::numeric_limits<T>::max();
    }
    if (exponent < -64)
    {
        return {};
    }
    const auto z    = working::from_raw(static_cast<std::uint32_t>(x.raw_value())) * ln2;
    auto       term = unit;
    auto       sum  = unit;
    for (int k = 1; k <= 13; ++k)
    {
        term = working::from_raw((term * z).raw_value() / k);
        sum += term;
    }
    auto p = multiply(sum.raw_value(), T::scale);
    if (exponent >= 32)
    {
        const auto shift = exponent - 32;
        if (p.high != 0 || p.low > (UINT64_MAX >> shift))
        {
            return std::numeric_limits<T>::max();
        }
        return T::from_raw(narrow<R>(p.low << shift, false));
    }
    const int shift = static_cast<int>(32 - exponent);
    if (shift >= 64)
    {
        return T::from_raw(narrow<R>(p.high >> (shift - 64), false));
    }
    return T::from_raw(narrow<R>(divide(p, word{1} << shift, false, rounding::toward_zero), false));
}
}  // namespace detail
/// @tparam T Scalar format.
/// @param angle Input radians.
/// @return Principal angle in radians.
template<fixed_point T>
constexpr T wrap_angle(T angle) noexcept
{
    return detail::finish<T>(detail::phase(angle));
}
/// @tparam T Scalar format.
/// @param angle Radians.
/// @param[out] s Sine.
/// @param[out] c Cosine.
template<fixed_point T>
constexpr void sincos(T angle, T& s, T& c) noexcept
{
    detail::working u;
    detail::working v;
    detail::rotate(detail::phase(angle), u, v);
    s = detail::finish<T>(u);
    c = detail::finish<T>(v);
}
/// @tparam T Scalar format.
/// @param y Vertical coordinate.
/// @param x Horizontal coordinate.
template<fixed_point T>
constexpr T atan2(T y, T x) noexcept
{
    const auto a     = detail::magnitude(x.raw_value());
    const auto b     = detail::magnitude(y.raw_value());
    const int  shift = 60 - static_cast<int>(std::bit_width(a | b));
    const auto norm  = [shift](detail::word n, bool neg)
    {
        const auto m = static_cast<std::int64_t>(shift < 0 ? n >> (-shift) : n << shift);
        return neg ? -m : m;
    };
    return detail::finish<T>(detail::direction(norm(b, y.raw_value() < 0), norm(a, x.raw_value() < 0)));
}
/// @tparam T Scalar format.
/// @param x Input in [-1,1], clamped at the endpoints.
template<fixed_point T>
constexpr T asin(T x) noexcept
{
    const auto u = clamp(detail::work(x), -detail::unit, detail::unit);
    return detail::finish<T>(atan2(u, sqrt(detail::unit - u * u)));
}
/// @tparam T Scalar format.
/// @param x Input in [-1,1], clamped at the endpoints.
template<fixed_point T>
constexpr T acos(T x) noexcept
{
    const auto u = clamp(detail::work(x), -detail::unit, detail::unit);
    return detail::finish<T>(atan2(sqrt(detail::unit - u * u), u));
}
/// @tparam T Scalar format.
/// @param x Real argument.
template<fixed_point T>
constexpr T atan(T x) noexcept
{
    return detail::finish<T>(atan2(detail::work(x), detail::unit));
}
/// @tparam T Scalar format.
/// @param base Positive base. Zero or negative bases return zero except for exponent zero.
/// @param exponent Real exponent.
template<fixed_point T>
constexpr T pow(T base, T exponent) noexcept
{
    if (exponent.raw_value() == 0)
    {
        return detail::finish<T>(detail::unit);
    }
    if (base.raw_value() <= 0)
    {
        return {};
    }
    return detail::exponential<T>(detail::logarithm(base) * detail::work(exponent));
}
/// @tparam T Scalar format.
/// @param x Dividend.
/// @param y Divisor. Zero returns zero.
template<fixed_point T>
constexpr T fmod(T x, T y) noexcept
{
    const auto d = detail::magnitude(y.raw_value());
    return d == 0 ? T{}
                  : T::from_raw(detail::narrow<typename T::storage_type>(detail::magnitude(x.raw_value()) % d,
                                                                         x.raw_value() < 0));
}
/// @tparam T Scalar format.
/// @param x Signed radicand.
template<fixed_point T>
constexpr T cbrt(T x) noexcept
{
    const auto   n = detail::times(detail::multiply(T::scale, T::scale), detail::magnitude(x.raw_value()));
    detail::word r = 0;
    for (auto bit = detail::word{1} << 63; bit != 0; bit >>= 1)
    {
        const auto next = r | bit;
        if (detail::times(detail::multiply(next, next), next) <= n)
        {
            r = next;
        }
    }
    return T::from_raw(detail::narrow<typename T::storage_type>(r, x.raw_value() < 0));
}
/// @tparam T Scalar format.
/// @param x Angle in radians.
template<fixed_point T>
constexpr T sin(T x) noexcept
{
    detail::working s;
    detail::working c;
    detail::rotate(detail::phase(x), s, c);
    return detail::finish<T>(s);
}
/// @tparam T Scalar format.
/// @param x Angle in radians.
template<fixed_point T>
constexpr T cos(T x) noexcept
{
    detail::working s;
    detail::working c;
    detail::rotate(detail::phase(x), s, c);
    return detail::finish<T>(c);
}
/// @tparam T Scalar format.
/// @param x Angle in radians.
template<fixed_point T>
constexpr T tan(T x) noexcept
{
    detail::working s;
    detail::working c;
    detail::rotate(detail::phase(x), s, c);
    return detail::finish<T>(s / c);
}
/// @tparam T Scalar format.
/// @param x Positive value. Nonpositive inputs return the lower endpoint.
template<fixed_point T>
constexpr T log2(T x) noexcept
{
    return x.raw_value() <= 0 ? std::numeric_limits<T>::lowest() : detail::finish<T>(detail::logarithm(x));
}
/// @tparam T Scalar format.
/// @param x Positive value. Nonpositive inputs return the lower endpoint.
template<fixed_point T>
constexpr T log(T x) noexcept
{
    return x.raw_value() <= 0 ? std::numeric_limits<T>::lowest()
                              : detail::finish<T>(detail::logarithm(x) * detail::ln2);
}
/// @tparam T Scalar format.
/// @param x Positive value. Nonpositive inputs return the lower endpoint.
template<fixed_point T>
constexpr T log10(T x) noexcept
{
    return x.raw_value() <= 0 ? std::numeric_limits<T>::lowest()
                              : detail::finish<T>(detail::logarithm(x) * detail::ln2 / detail::ln10);
}
/// @tparam T Scalar format.
/// @param x Real exponent.
template<fixed_point T>
constexpr T exp2(T x) noexcept
{
    return detail::exponential<T>(detail::work(x));
}
/// @tparam T Scalar format.
/// @param x Real exponent.
template<fixed_point T>
constexpr T exp(T x) noexcept
{
    return detail::exponential<T>(detail::work(x) / detail::ln2);
}
/// @tparam T Scalar format.
/// @param x Real argument.
template<fixed_point T>
constexpr T sinh(T x) noexcept
{
    const auto z     = detail::work(x) / detail::ln2;
    const auto m     = abs(z);
    const auto value = detail::exponential<T>(m - detail::unit) - detail::exponential<T>(-m - detail::unit);
    return z.raw_value() < 0 ? -value : value;
}
/// @tparam T Scalar format.
/// @param x Real argument.
template<fixed_point T>
constexpr T cosh(T x) noexcept
{
    const auto z     = detail::work(x) / detail::ln2;
    const auto m     = abs(z);
    const auto value = detail::exponential<T>(m - detail::unit) + detail::exponential<T>(-m - detail::unit);
    return value;
}
/// @tparam T Scalar format.
/// @param x Real argument.
template<fixed_point T>
constexpr T tanh(T x) noexcept
{
    const auto u = detail::work(x);
    const auto z = detail::exponential<detail::working>(-(abs(u) + abs(u)) / detail::ln2);
    const auto r = (detail::unit - z) / (detail::unit + z);
    return detail::finish<T>(u.raw_value() < 0 ? -r : r);
}
/// @tparam T Scalar format.
/// @param x Angle in radians.
template<fixed_point T>
constexpr T degrees(T x) noexcept
{
    return multiply_as<T>(x, detail::constant<detail::working>("57.2957795130823208768"), rounding::nearest);
}
/// @tparam T Scalar format.
/// @param x Angle in degrees.
template<fixed_point T>
constexpr T radians(T x) noexcept
{
    return multiply_as<T>(x, detail::constant<detail::working>("0.01745329251994329577"), rounding::nearest);
}
}  // namespace microfplib
#endif
