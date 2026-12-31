// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file fixed_traits.hpp
/// @brief Type traits for fixed-point numbers.
/// @details Provides compile-time utilities for working with fixed-point types.

#pragma once

#ifndef MICROFPLIB_FIXED_TRAITS_HPP
#define MICROFPLIB_FIXED_TRAITS_HPP

#include <type_traits>
#include <cstdint>

namespace microfplib
{
template<typename StorageType, int FractionalDigits>
class fixed;

/// @brief Trait to check if a type is a fixed-point type.
template<typename T>
struct is_fixed : std::false_type
{
};

/// @brief Specialization for fixed-point types.
template<typename StorageType, int FractionalDigits>
struct is_fixed<fixed<StorageType, FractionalDigits>> : std::true_type
{
};

/// @tparam T Candidate decimal or binary scalar.
template<class T>
inline constexpr bool is_fixed_v = is_fixed<std::remove_cv_t<T>>::value;
/// @tparam T Candidate scalar format.
template<class T>
concept fixed_point = is_fixed_v<T>;

/// @brief Type promotion trait for intermediate calculations.
/// @details Promotes integral types to larger types to avoid overflow.
template<typename T>
struct promote_type
{
    using type = T;
};

template<>
struct promote_type<int8_t>
{
    using type = int16_t;
};
template<>
struct promote_type<uint8_t>
{
    using type = uint16_t;
};
template<>
struct promote_type<int16_t>
{
    using type = int32_t;
};
template<>
struct promote_type<uint16_t>
{
    using type = uint32_t;
};
template<>
struct promote_type<int32_t>
{
    using type = int64_t;
};
template<>
struct promote_type<uint32_t>
{
    using type = uint64_t;
};
template<>
struct promote_type<int64_t>
{
    using type = int64_t;
};
template<>
struct promote_type<uint64_t>
{
    using type = uint64_t;
};

template<typename T>
using promote_type_t = typename promote_type<T>::type;

}  // namespace microfplib

#endif  // MICROFPLIB_FIXED_TRAITS_HPP
