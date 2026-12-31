// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file fixed.hpp
/// @brief Primary fixed-point type definition and core functionality.
/// @details Provides the `fixed` template class for fixed-point arithmetic with
///          saturating operations using wide intermediates and comprehensive operator support.

#pragma once

#ifndef MICROFPLIB_FIXED_HPP
#define MICROFPLIB_FIXED_HPP

#include <cstdint>
#include <concepts>
#include <type_traits>
#include "detail/scalar.hpp"
#include "compiler_features.hpp"
#include "fixed_traits.hpp"

namespace microfplib
{

/// @brief Compile-time integer power calculation for C++11 compatibility.
/// @tparam Base Base value.
/// @tparam Exponent Exponent value.
template<typename T, T Base, int Exponent>
struct int_pow
{
    static constexpr T value = Base * int_pow<T, Base, Exponent - 1>::value;
};

/// @brief Base case for int_pow: Base^0 = 1.
template<typename T, T Base>
struct int_pow<T, Base, 0>
{
    static constexpr T value = 1;
};

namespace detail
{
/// @tparam R Storage integer.
/// @tparam D Decimal places.
template<class R, int D>
constexpr R decimal_scale() noexcept
{
    static_assert(std::is_integral_v<R> && sizeof(R) <= 8 && !std::is_same_v<R, bool>);
    static_assert(D >= 0 && D <= std::numeric_limits<R>::digits10);
    R result = 1;
    for (int i = 0; i < D; ++i)
    {
        result *= 10;
    }
    return result;
}
}  // namespace detail
/// Saturating decimal scalar.
/// @tparam StorageType Integer storage through 64 bits.
/// @tparam FractionalDigits Decimal places whose scale fits the representation.
template<class StorageType, int FractionalDigits>
class fixed : public detail::scalar<fixed<StorageType, FractionalDigits>, StorageType,
                                    detail::decimal_scale<StorageType, FractionalDigits>()>
{
    using R = StorageType;

public:
    static constexpr R scale   = detail::decimal_scale<R, FractionalDigits>();
    constexpr fixed() noexcept = default;
    /// @param input Real value. NaN maps to zero and infinities saturate.
    constexpr explicit fixed(double input) noexcept
    {
        constexpr auto high = std::numeric_limits<R>::max();
        constexpr auto low  = std::numeric_limits<R>::min();
        if (input != input)
        {
            return;
        }
        if (input >= static_cast<double>(high) / scale)
        {
            this->raw_ = high;
            return;
        }
        if (input <= static_cast<double>(low) / scale)
        {
            this->raw_ = low;
            return;
        }
        const auto x = input * scale;
        if (x >= static_cast<double>(high))
        {
            this->raw_ = high;
        }
        else if (x <= static_cast<double>(low))
        {
            this->raw_ = low;
        }
        else
        {
            this->raw_ = static_cast<R>(x);
        }
    }
    /// @param input Whole units.
    template<std::integral I>
    constexpr explicit fixed(I input) noexcept
    {
        this->raw_ = detail::scaled<R>(detail::magnitude(input), scale, 1, input < 0);
    }
    /// @param whole Whole units.
    /// @param fractional Signed additional raw counts.
    constexpr fixed(R whole, R fractional) noexcept
    {
        // Combine before clamping so opposite signs can cancel.
        auto product = detail::multiply(detail::magnitude(whole), scale);
        auto f       = detail::magnitude(fractional);
        bool neg     = whole < 0;
        if (neg == (fractional < 0))
        {
            product.low += f;
            product.high += product.low < f;
        }
        else if (!product.high && f > product.low)
        {
            product.low = f - product.low;
            neg         = !neg;
        }
        else
        {
            product.high -= product.low < f;
            product.low -= f;
        }
        this->raw_ = detail::narrow<R>(product.high ? UINT64_MAX : product.low, neg);
    }
    /// Number of decimal places.
    static constexpr int fractional_digits() noexcept { return FractionalDigits; }
    /// Whole units truncated toward zero.
    constexpr R whole() const noexcept { return this->raw_ / scale; }
    /// Signed remainder in raw counts.
    constexpr R fractional() const noexcept { return this->raw_ % scale; }
    /// Saturated whole units.
    constexpr int to_int() const noexcept { return detail::narrow<int>(detail::magnitude(whole()), this->raw_ < 0); }
    /// Increment by one unit.
    constexpr fixed& operator++() & noexcept { return *this += fixed(1); }
    /// Decrement by one unit.
    constexpr fixed& operator--() & noexcept { return *this -= fixed(1); }
    /// Return the previous value and increment.
    constexpr fixed operator++(int) & noexcept  // NOLINT(cert-dcl21-cpp) Mutation requires an lvalue.
    {
        auto old = *this;
        ++*this;
        return old;
    }
    /// Return the previous value and decrement.
    constexpr fixed operator--(int) & noexcept  // NOLINT(cert-dcl21-cpp) Mutation requires an lvalue.
    {
        auto old = *this;
        --*this;
        return old;
    }
};
}  // namespace microfplib
#endif
