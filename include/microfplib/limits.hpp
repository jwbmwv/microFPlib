// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_LIMITS_HPP
#define MICROFPLIB_LIMITS_HPP
#include "fixed.hpp"
#include "binary_fixed.hpp"
namespace microfplib
{
/// @tparam T Candidate scalar.
template<class T>
struct is_binary_fixed : std::false_type
{
};
/// @tparam R Integer representation.
/// @tparam F Fractional bits.
template<class R, int F>
struct is_binary_fixed<binary_fixed<R, F>> : std::true_type
{
};

/// @tparam T Scalar whose representation is described.
template<fixed_point T>
struct fixed_point_traits
{
    using storage_type                      = typename T::storage_type;
    static constexpr bool is_binary         = is_binary_fixed<std::remove_cv_t<T>>::value;
    static constexpr bool is_signed         = std::is_signed_v<storage_type>;
    static constexpr int  radix             = is_binary ? 2 : 10;
    static constexpr int  fractional_digits = []
    {
        if constexpr (is_binary)
        {
            return T::fractional_bits;
        }
        else
        {
            return T::fractional_digits();
        }
    }();
    static constexpr auto scale = T::scale;
};
namespace detail
{
/// @tparam T Fixed-point scalar.
template<class T>
struct scalar_limits : std::numeric_limits<typename T::storage_type>
{
    using R                            = typename T::storage_type;
    static constexpr bool is_integer   = T::scale == 1;
    static constexpr bool is_exact     = true;
    static constexpr bool is_modulo    = false;
    static constexpr bool traps        = false;
    static constexpr int  radix        = fixed_point_traits<T>::radix;
    static constexpr int  digits       = radix == 2 ? std::numeric_limits<R>::digits : std::numeric_limits<R>::digits10;
    static constexpr int  max_digits10 = std::numeric_limits<R>::digits10 + 2;
    static constexpr auto round_style  = std::round_toward_zero;
    /// Smallest positive count.
    static constexpr T min() noexcept { return T::from_raw(1); }
    /// Most negative value or unsigned zero.
    static constexpr T lowest() noexcept { return T::from_raw(std::numeric_limits<R>::lowest()); }
    /// Upper endpoint.
    static constexpr T max() noexcept { return T::from_raw(std::numeric_limits<R>::max()); }
    /// Spacing between successive values.
    static constexpr T epsilon() noexcept { return min(); }
    static constexpr T round_error() noexcept { return T::from_raw(narrow<R>(T::scale, false)); }
    static constexpr T infinity() noexcept { return {}; }
    static constexpr T quiet_NaN() noexcept { return {}; }
    static constexpr T signaling_NaN() noexcept { return {}; }
    static constexpr T denorm_min() noexcept { return min(); }
};
}  // namespace detail
}  // namespace microfplib
// The standard permits numeric_limits specializations for program-defined types.
// NOLINTBEGIN(cert-dcl58-cpp)
namespace std
{
template<class R, int F>
struct numeric_limits<microfplib::fixed<R, F>> : microfplib::detail::scalar_limits<microfplib::fixed<R, F>>
{
};
template<class R, int F>
struct numeric_limits<microfplib::binary_fixed<R, F>>
    : microfplib::detail::scalar_limits<microfplib::binary_fixed<R, F>>
{
};
}  // namespace std
// NOLINTEND(cert-dcl58-cpp)
#endif
