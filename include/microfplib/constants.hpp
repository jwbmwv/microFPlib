// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_CONSTANTS_HPP
#define MICROFPLIB_CONSTANTS_HPP
#include "chars.hpp"
namespace microfplib
{
namespace detail
{
/// @tparam T Fixed-point destination.
/// @param digits Positive constant in decimal notation.
template<fixed_point T>
consteval T constant(std::string_view digits)
{
    T x{};
    return from_chars(digits, x, rounding::nearest) ? x : std::numeric_limits<T>::max();
}
}  // namespace detail
template<fixed_point T>
inline constexpr T pi_v = detail::constant<T>("3.141592653589793238462643383279502884197");
template<fixed_point T>
inline constexpr T e_v = detail::constant<T>("2.718281828459045235360287471352662497757");
template<fixed_point T>
inline constexpr T sqrt2_v = detail::constant<T>("1.414213562373095048801688724209698078569");
}  // namespace microfplib
#endif
