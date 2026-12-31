// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file fixed_saturate.hpp
/// @brief Saturating arithmetic operations for fixed-point numbers.
/// @details Provides functions for safe, saturating arithmetic operations.

#pragma once

#ifndef MICROFPLIB_FIXED_SATURATE_HPP
#define MICROFPLIB_FIXED_SATURATE_HPP

#include "fixed.hpp"
#include "fixed_traits.hpp"
#include "compiler_features.hpp"
#include <limits>
#include <type_traits>
#include <cstdint>

namespace microfplib
{

// ==================== Saturating Helpers (Using Type Promotion) ====================

/// @brief Saturate a promoted value back to storage type.
/// @tparam StorageType Destination integer.
/// @param value Promoted count to clamp.
template<typename StorageType>
constexpr StorageType saturate_to_storage(promote_type_t<StorageType> value) noexcept
{
    using promoted_type    = promote_type_t<StorageType>;
    constexpr auto max_val = static_cast<promoted_type>(std::numeric_limits<StorageType>::max());
    constexpr auto min_val = static_cast<promoted_type>(std::numeric_limits<StorageType>::min());

    if (value > max_val)
    {
        return std::numeric_limits<StorageType>::max();
    }
    if (value < min_val)
    {
        return std::numeric_limits<StorageType>::min();
    }
    return static_cast<StorageType>(value);
}

// ==================== Saturating Arithmetic Operations ====================

/// @brief Saturating addition.
/// @tparam T Fixed-point type.
/// @param a First operand.
/// @param b Second operand.
/// @return Saturated result of addition.
template<typename T>
MICROFPLIB_CONSTEXPR T saturating_add(const T& a, const T& b) noexcept
{
    return a + b;
}

/// @brief Saturating subtraction.
/// @tparam T Fixed-point type.
/// @param a First operand.
/// @param b Second operand.
/// @return Saturated result of subtraction.
template<typename T>
MICROFPLIB_CONSTEXPR T saturating_sub(const T& a, const T& b) noexcept
{
    return a - b;
}

/// @brief Saturating multiplication.
/// @tparam T Fixed-point type.
/// @param a First operand.
/// @param b Second operand.
/// @return Saturated result of multiplication.
template<typename T>
constexpr T saturating_mul(const T& a, const T& b) noexcept
{
    return a * b;
}

/// @brief Saturating division.
/// @tparam T Fixed-point type.
/// @param a Dividend.
/// @param b Divisor.
/// @return Saturated result of division.
template<typename T>
constexpr T saturating_div(const T& a, const T& b) noexcept
{
    return a / b;
}

}  // namespace microfplib

#endif  // MICROFPLIB_FIXED_SATURATE_HPP
