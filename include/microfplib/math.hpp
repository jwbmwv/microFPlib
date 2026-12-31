// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_MATH_HPP
#define MICROFPLIB_MATH_HPP
#include "binary_fixed.hpp"
#include "detail/extended.hpp"
#include "fixed.hpp"
namespace microfplib
{
/// @tparam T Scalar format.
/// @param x Value to round to whole units.
/// @param mode Rounding direction, nearest ties away from zero.
template<class T>
constexpr T round(T x, rounding mode = rounding::nearest) noexcept
{
    using R          = typename T::storage_type;
    const bool neg   = x.raw_value() < 0;
    const auto n     = detail::magnitude(x.raw_value());
    const auto whole = detail::rounded(n / T::scale, n % T::scale, T::scale, neg, mode);
    return T::from_raw(detail::scaled<R>(whole, T::scale, 1, neg));
}
/// @tparam T Scalar format.
/// @param x Value to round down.
template<class T>
constexpr T floor(T x) noexcept
{
    return round(x, rounding::toward_negative_infinity);
}
/// @tparam T Scalar format.
/// @param x Value to round up.
template<class T>
constexpr T ceil(T x) noexcept
{
    return round(x, rounding::toward_positive_infinity);
}
/// @tparam T Scalar format.
/// @param x Value to round toward zero.
template<class T>
constexpr T trunc(T x) noexcept
{
    return round(x, rounding::toward_zero);
}
/// @tparam T Scalar format.
/// @param x Value whose saturated magnitude is returned.
template<class T>
constexpr T abs(T x) noexcept
{
    return x.raw_value() < 0 ? -x : x;
}
/// @tparam T Scalar format.
/// @param x Value to classify as negative, zero or positive.
template<class T>
constexpr int sign(T x) noexcept
{
    return (x.raw_value() > 0) - (x.raw_value() < 0);
}
namespace detail
{
/// Floor of an unsigned double-word square root.
/// @param n Radicand in squared counts.
constexpr word root(wide n) noexcept
{
    word result = 0;
    if (n.high == 0 && n.low == 0)
    {
        return 0;
    }
    const auto bits = n.high != 0 ? 64 + std::bit_width(n.high) : std::bit_width(n.low);
    for (word bit = word{1} << ((bits - 1) / 2); bit != 0; bit >>= 1)
    {
        const auto candidate = result | bit;
        if (multiply(candidate, candidate) <= n)
        {
            result = candidate;
        }
    }
    return result;
}
}  // namespace detail
/// @tparam T Scalar format.
/// @param x Nonnegative input.
/// @param[out] out Root truncated toward zero, unchanged on negative input.
template<class T>
constexpr bool try_sqrt(T x, T& out) noexcept
{
    if (x.raw_value() < 0)
    {
        return false;
    }
    out = T::from_raw(static_cast<typename T::storage_type>(detail::root(detail::multiply(x.raw_value(), T::scale))));
    return true;
}
/// @tparam T Scalar format.
/// @param x Radicand. Negative inputs return zero.
template<class T>
constexpr T sqrt(T x) noexcept
{
    T out{};
    try_sqrt(x, out);
    return out;
}
/// @tparam T Scalar format.
/// @param x Divisor. Zero saturates at the positive endpoint.
template<class T>
constexpr T reciprocal(T x) noexcept
{
    return T::from_raw(detail::scaled<typename T::storage_type>(T::scale, T::scale, detail::magnitude(x.raw_value()),
                                                                x.raw_value() < 0));
}
/// @tparam T Scalar format.
/// @param x Positive radicand. Nonpositive inputs return zero.
template<class T>
constexpr T reciprocal_sqrt(T x) noexcept
{
    if (x.raw_value() <= 0)
    {
        return {};
    }
    // Find the largest raw r satisfying r*r*x <= scale^3 without rounding sqrt(x).
    const auto bound    = detail::times(detail::multiply(T::scale, T::scale), T::scale);
    using R             = typename T::storage_type;
    detail::word result = 0;
    for (auto bit = std::bit_floor(static_cast<detail::word>(std::numeric_limits<R>::max())); bit != 0; bit >>= 1)
    {
        const auto candidate = result | bit;
        if (detail::times(detail::multiply(candidate, candidate), x.raw_value()) <= bound)
        {
            result = candidate;
        }
    }
    return T::from_raw(static_cast<R>(result));
}
/// @tparam T Scalar format.
/// @param x First leg.
/// @param y Second leg.
template<class T>
constexpr T hypot(T x, T y) noexcept
{
    using R         = typename T::storage_type;
    auto       a    = detail::magnitude(x.raw_value());
    auto       b    = detail::magnitude(y.raw_value());
    auto       u    = detail::multiply(a, a);
    auto       v    = detail::multiply(b, b);
    const auto low  = u.low + v.low;
    auto       high = u.high + v.high;
    if (high < u.high || (low < u.low && high == UINT64_MAX))
    {
        return T::from_raw(std::numeric_limits<R>::max());
    }
    return T::from_raw(detail::narrow<R>(detail::root({high + (low < u.low), low}), false));
}
/// @tparam T Scalar format.
/// @param a Start value.
/// @param b End value.
/// @param t Fraction clamped to [0,1]. The step truncates toward the start.
template<class T>
constexpr T lerp(T a, T b, T t) noexcept
{
    if (t.raw_value() <= 0)
    {
        return a;
    }
    const auto weight = static_cast<detail::word>(t.raw_value());
    if (weight >= static_cast<detail::word>(T::scale))
    {
        return b;
    }
    const auto start    = static_cast<detail::word>(a.raw_value());
    const auto end      = static_cast<detail::word>(b.raw_value());
    const auto distance = a < b ? end - start : start - end;
    const auto step     = detail::divide(detail::multiply(distance, weight), T::scale, false, rounding::toward_zero);
    return T::from_raw(static_cast<typename T::storage_type>(a < b ? start + step : start - step));
}
/// @brief Compute minimum of two values.
/// @tparam T Fixed-point type.
/// @param a First value.
/// @param b Second value.
/// @return Minimum of a and b.
template<typename T>
constexpr T min(const T& a, const T& b) noexcept
{
    return a.raw_value() < b.raw_value() ? a : b;
}

/// @brief Compute maximum of two values.
/// @tparam T Fixed-point type.
/// @param a First value.
/// @param b Second value.
/// @return Maximum of a and b.
template<typename T>
constexpr T max(const T& a, const T& b) noexcept
{
    return a.raw_value() > b.raw_value() ? a : b;
}

/// @brief Clamp a value between minimum and maximum.
/// @tparam T Fixed-point type.
/// @param value Value to clamp.
/// @param min_val Minimum value.
/// @param max_val Maximum value.
/// @return Clamped value.
template<typename T>
constexpr T clamp(const T& value, const T& min_val, const T& max_val) noexcept
{
    return max(min_val, min(value, max_val));
}

/// Euclidean magnitude in raw counts, saturated after taking the root.
/// @tparam T Scalar representation.
/// @param squares Sum of squared raw counts.
template<class T>
constexpr T root_sum_squares(std::uint64_t squares) noexcept
{
    return T::from_raw(detail::narrow<typename T::storage_type>(detail::root({0, squares}), false));
}
/// Normalize one component without rounding the norm or clipping it to the scalar range.
/// @tparam T Scalar with at most 32 bits of storage.
/// @param x Vector component.
/// @param squares Nonzero sum of squared raw counts of all components.
template<class T>
    requires(sizeof(typename T::storage_type) <= 4)
constexpr T unit_component(T x, std::uint64_t squares) noexcept
{
    using R = typename T::storage_type;
    if (squares == 0)
    {
        return {};
    }
    const auto   scaled = detail::magnitude(x.raw_value()) * T::scale;
    const auto   bound  = detail::multiply(scaled, scaled);
    detail::word r      = 0;
    for (auto bit = std::bit_floor(static_cast<detail::word>(T::scale)); bit != 0; bit >>= 1)
    {
        const auto next = r | bit;
        if (next <= T::scale && detail::multiply(next * next, squares) <= bound)
        {
            r = next;
        }
    }
    return T::from_raw(detail::narrow<R>(r, x.raw_value() < 0));
}
}  // namespace microfplib
#include "q16_math.hpp"
#endif
