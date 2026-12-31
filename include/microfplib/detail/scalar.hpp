// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_DETAIL_SCALAR_HPP
#define MICROFPLIB_DETAIL_SCALAR_HPP
#include "../accumulator.hpp"
#include "../arch/arm_dsp.hpp"
namespace microfplib::detail
{
/// Common storage and saturating arithmetic.
/// @tparam T Concrete scalar type.
/// @tparam R Storage integer.
/// @tparam Scale Counts per unit.
template<class T, class R, word Scale>
class scalar
{
    static constexpr R hi = std::numeric_limits<R>::max();
    static constexpr R lo = std::numeric_limits<R>::min();

protected:
    R raw_{};

public:
    using storage_type = R;
    /// @param raw Unscaled storage bits.
    static constexpr T from_raw(R raw) noexcept
    {
        T v;
        v.raw_ = raw;
        return v;
    }
    /// Return the stored count.
    constexpr R raw_value() const noexcept { return raw_; }
    /// Convert to single precision.
    constexpr float to_float() const noexcept { return static_cast<float>(raw_) / Scale; }
    /// Convert to double precision.
    constexpr double to_double() const noexcept { return static_cast<double>(raw_) / Scale; }
    /// @param other Scalar of the same format.
    constexpr auto operator<=>(const scalar& other) const noexcept = default;
    /// @tparam Other Source fixed format.
    /// @param x Source value.
    /// @param mode Direction for inexact conversions.
    template<class Other>
    static constexpr T from_fixed(Other x, rounding mode = rounding::toward_zero) noexcept
    {
        return from_raw(scaled<R>(magnitude(x.raw_value()), Scale, Other::scale, x.raw_value() < 0, mode));
    }
    /// @param numerator Signed dividend.
    /// @param denominator Signed divisor.
    /// @param[out] out Saturated quotient, unchanged on zero divisor.
    /// @param mode Rounding direction.
    static constexpr bool try_from_ratio(std::int64_t numerator, std::int64_t denominator, T& out,
                                         rounding mode = rounding::toward_zero) noexcept
    {
        if (denominator == 0)
        {
            return false;
        }
        out = from_raw(
            scaled<R>(magnitude(numerator), Scale, magnitude(denominator), (numerator < 0) != (denominator < 0), mode));
        return true;
    }
    /// @param a Dividend.
    /// @param b Divisor.
    /// @param[out] out Saturated result, unchanged on zero divisor.
    /// @param mode Rounding direction.
    static constexpr bool try_divide(T a, T b, T& out, rounding mode = rounding::toward_zero) noexcept
    {
        if (!b.raw_)
        {
            return false;
        }
        const bool neg = (a.raw_ < 0) != (b.raw_ < 0);
        if constexpr (sizeof(R) <= 4)
        {
            using division_type = std::conditional_t<(sizeof(R) <= 2), std::uint32_t, std::uint64_t>;
            const auto n        = static_cast<division_type>(magnitude(a.raw_)) * static_cast<division_type>(Scale);
            const auto d        = static_cast<division_type>(magnitude(b.raw_));
            out                 = from_raw(narrow<R>(rounded(n / d, n % d, d, neg, mode), neg));
        }
        else
        {
            out = from_raw(scaled<R>(magnitude(a.raw_), Scale, magnitude(b.raw_), neg, mode));
        }
        return true;
    }
    /// @param a First addend.
    /// @param b Second addend.
    /// @param[out] out Sum, unchanged on overflow.
    static constexpr bool try_add(T a, T b, T& out) noexcept
    {
        if (b.raw_ > 0 && a.raw_ > hi - b.raw_)
        {
            return false;
        }
        if constexpr (std::is_signed_v<R>)
        {
            if (b.raw_ < 0 && a.raw_ < lo - b.raw_)
            {
                return false;
            }
        }
        out = a + b;
        return true;
    }
    /// @param a Minuend.
    /// @param b Subtrahend.
    /// @param[out] out Difference, unchanged on overflow.
    static constexpr bool try_subtract(T a, T b, T& out) noexcept
    {
        if (b.raw_ > 0 && a.raw_ < lo + b.raw_)
        {
            return false;
        }
        if constexpr (std::is_signed_v<R>)
        {
            if (b.raw_ < 0 && a.raw_ > hi + b.raw_)
            {
                return false;
            }
        }
        out = a - b;
        return true;
    }
    /// @param a Multiplicand.
    /// @param b Multiplier.
    /// @param[out] out Product, unchanged if the rounded count is out of range.
    /// @param mode Rounding direction.
    static constexpr bool try_multiply(T a, T b, T& out, rounding mode = rounding::toward_zero) noexcept
    {
        T temp{};
        if (!convert(product(a.raw_, b.raw_), {0, Scale}, mode, temp))
        {
            return false;
        }
        out = temp;
        return true;
    }
    /// @param lhs First input span.
    /// @param rhs Second input of equal length.
    /// @param[out] out Result, unchanged on length mismatch or partial sum overflow.
    /// @param mode Final rounding direction.
    static constexpr bool try_dot(std::span<const T> lhs, std::span<const T> rhs, T& out,
                                  rounding mode = rounding::toward_zero) noexcept

    {
        if (lhs.size() != rhs.size())
        {
            return false;
        }
        accumulator<T> sum;
        for (std::size_t i = 0; i < lhs.size(); ++i)
        {
            if (!sum.try_mac(lhs[i], rhs[i]))
            {
                return false;
            }
        }
        out = sum.value(mode);
        return true;
    }
    /// @param other Addend.
    constexpr T operator+(T other) const noexcept
    {
        const auto b = other.raw_;
#if MICROFPLIB_ARM_DSP
        if (!std::is_constant_evaluated())
        {
            if constexpr (std::is_same_v<R, std::int32_t>)
            {
                return from_raw(__qadd(raw_, b));
            }
            else if constexpr (sizeof(R) <= 2 && std::is_signed_v<R>)
            {
                return from_raw(static_cast<R>(__ssat(raw_ + b, sizeof(R) * 8)));
            }
            else if constexpr (sizeof(R) <= 2)
            {
                return from_raw(static_cast<R>(__usat(raw_ + b, sizeof(R) * 8)));
            }
        }
#endif
        if (b > 0 && raw_ > hi - b)
        {
            return from_raw(hi);
        }
        if constexpr (std::is_signed_v<R>)
        {
            if (b < 0 && raw_ < lo - b)
            {
                return from_raw(lo);
            }
        }
        return from_raw(static_cast<R>(raw_ + b));
    }
    /// @param other Subtrahend.
    constexpr T operator-(T other) const noexcept
    {
        const auto b = other.raw_;
#if MICROFPLIB_ARM_DSP
        if (!std::is_constant_evaluated())
        {
            if constexpr (std::is_same_v<R, std::int32_t>)
            {
                return from_raw(__qsub(raw_, b));
            }
            else if constexpr (sizeof(R) <= 2 && std::is_signed_v<R>)
            {
                return from_raw(static_cast<R>(__ssat(raw_ - b, sizeof(R) * 8)));
            }
            else if constexpr (sizeof(R) <= 2)
            {
                return from_raw(static_cast<R>(__usat(raw_ - b, sizeof(R) * 8)));
            }
        }
#endif
        if (b > 0 && raw_ < lo + b)
        {
            return from_raw(lo);
        }
        if constexpr (std::is_signed_v<R>)
        {
            if (b < 0 && raw_ > hi + b)
            {
                return from_raw(hi);
            }
        }
        return from_raw(static_cast<R>(raw_ - b));
    }
    /// Saturating negation.
    constexpr T operator-() const noexcept { return T{} - from_raw(raw_); }
    /// Unary identity.
    constexpr T operator+() const noexcept { return from_raw(raw_); }
    /// @param other Multiplier. The product truncates toward zero.
    constexpr T operator*(T other) const noexcept
    {
        if constexpr (sizeof(R) <= 4 && std::is_signed_v<R>)
        {
            using P      = std::conditional_t<(sizeof(R) <= 2), std::int32_t, std::int64_t>;
            const auto p = static_cast<P>(raw_) * other.raw_ / static_cast<P>(Scale);
            if (p > hi)
            {
                return from_raw(hi);
            }
            return from_raw(p < lo ? lo : static_cast<R>(p));
        }
        else
        {
            return from_raw(scaled<R>(magnitude(raw_), magnitude(other.raw_), Scale, (raw_ < 0) != (other.raw_ < 0)));
        }
    }
    /// @param other Divisor. Zero selects the endpoint by dividend sign.
    constexpr T operator/(T other) const noexcept
    {
        T result;
        return try_divide(from_raw(raw_), other, result) ? result : from_raw(raw_ < 0 ? lo : hi);
    }
    /// @param other Addend.
    constexpr T& operator+=(T other) noexcept { return static_cast<T&>(*this) = *this + other; }
    /// @param other Subtrahend.
    constexpr T& operator-=(T other) noexcept { return static_cast<T&>(*this) = *this - other; }
    /// @param other Multiplier.
    constexpr T& operator*=(T other) noexcept { return static_cast<T&>(*this) = *this * other; }
    /// @param other Divisor.
    constexpr T& operator/=(T other) noexcept { return static_cast<T&>(*this) = *this / other; }
};
}  // namespace microfplib::detail
#endif
