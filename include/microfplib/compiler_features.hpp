// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file compiler_features.hpp
/// @brief Compiler feature detection for MICROFPLIB library.

#pragma once

#ifndef MICROFPLIB_COMPILER_FEATURES_HPP
#define MICROFPLIB_COMPILER_FEATURES_HPP

// ==================== Library Configuration ====================
// MICROFPLIB_AUTODETECT_SIMD: Enable automatic SIMD feature detection
// MICROFPLIB_NO_EXCEPTIONS: Build without exceptions
// MICROFPLIB_NO_RTTI: Build without RTTI
// MICROFPLIB_EMBEDDED: Favor small-footprint embedded defaults

#if defined(MICROFPLIB_AUTODETECT_SIMD)
#if !defined(CONFIG_MICROFPLIB_NEON) && defined(__ARM_NEON)
#define CONFIG_MICROFPLIB_NEON
#endif
#if !defined(CONFIG_MICROFPLIB_MVE) && defined(__ARM_FEATURE_MVE)
#define CONFIG_MICROFPLIB_MVE
#endif
#if !defined(CONFIG_MICROFPLIB_AVX) && (defined(__AVX__) || defined(__AVX2__))
#define CONFIG_MICROFPLIB_AVX
#endif
#endif

// ==================== Exceptions / RTTI ====================
#if defined(MICROFPLIB_NO_EXCEPTIONS) || !defined(__cpp_exceptions)
#define MICROFPLIB_HAS_EXCEPTIONS 0
#else
#define MICROFPLIB_HAS_EXCEPTIONS 1
#endif

#if defined(MICROFPLIB_NO_RTTI)
#define MICROFPLIB_HAS_RTTI 0
#elif defined(__cpp_rtti) || defined(__GXX_RTTI) || defined(_CPPRTTI)
#define MICROFPLIB_HAS_RTTI 1
#else
#define MICROFPLIB_HAS_RTTI 0
#endif

// ==================== C++14 Features ====================
#if __cplusplus >= 201402L
#define MICROFPLIB_CONSTEXPR constexpr
#define MICROFPLIB_CONSTEXPR14 constexpr
#else
#define MICROFPLIB_CONSTEXPR
#define MICROFPLIB_CONSTEXPR14
#endif

// ==================== C++17 Features ====================
// Note: MICROFPLIB_NODISCARD must be placed BEFORE the return type in function declarations
// Correct: MICROFPLIB_NODISCARD MICROFPLIB_CONSTEXPR ReturnType func()
// Incorrect: MICROFPLIB_CONSTEXPR MICROFPLIB_NODISCARD ReturnType func()
#if __cplusplus >= 201703L
#define MICROFPLIB_NODISCARD [[nodiscard]]
#define MICROFPLIB_CONSTEXPR17 constexpr
#define MICROFPLIB_INLINE_VAR inline
#define MICROFPLIB_IF_CONSTEXPR if constexpr
#else
#define MICROFPLIB_NODISCARD
#define MICROFPLIB_CONSTEXPR17
#define MICROFPLIB_INLINE_VAR static
#define MICROFPLIB_IF_CONSTEXPR if
#endif

// ==================== C++20 Features ====================
#if __cplusplus >= 202002L
#define MICROFPLIB_CONSTEXPR20 constexpr
#define MICROFPLIB_CONSTEVAL consteval
#define MICROFPLIB_CONSTINIT constinit
#define MICROFPLIB_LIKELY [[likely]]
#define MICROFPLIB_UNLIKELY [[unlikely]]
#else
#define MICROFPLIB_CONSTEXPR20
#define MICROFPLIB_CONSTEVAL constexpr
#define MICROFPLIB_CONSTINIT
#define MICROFPLIB_LIKELY
#define MICROFPLIB_UNLIKELY
#endif

// ==================== C++23 Features ====================
#if __cplusplus >= 202302L
#define MICROFPLIB_CONSTEXPR23 constexpr
#define MICROFPLIB_IF_CONSTEVAL if consteval
#include <utility>
#define MICROFPLIB_UNREACHABLE() std::unreachable()
#else
#define MICROFPLIB_CONSTEXPR23
#define MICROFPLIB_IF_CONSTEVAL if (false)
// Compiler-specific unreachable hints for older standards
#if defined(__GNUC__) || defined(__clang__)
#define MICROFPLIB_UNREACHABLE() __builtin_unreachable()
#elif defined(_MSC_VER)
#define MICROFPLIB_UNREACHABLE() __assume(0)
#else
#define MICROFPLIB_UNREACHABLE() \
    do                           \
    {                            \
    } while (0)
#endif
#endif

// ==================== C++26 Features ====================
#if __cplusplus >= 202600L
#define MICROFPLIB_CONSTEXPR26 constexpr
// C++26 makes std::sin, std::cos, std::sqrt, etc. constexpr
#define MICROFPLIB_CONSTEXPR_TRIG constexpr
#else
#define MICROFPLIB_CONSTEXPR26
#define MICROFPLIB_CONSTEXPR_TRIG
#endif

// ==================== Type Conversion ====================
#if __cplusplus >= 202002L
#include <bit>
#define MICROFPLIB_BIT_CAST(T, val) std::bit_cast<T>(val)
#else
// C++11 fallback: Use memcpy-based type conversion (safe, well-defined)
// This avoids strict aliasing violations that reinterpret_cast can cause
#include <cstring>
#include <type_traits>

namespace microfplib
{
namespace detail
{
template<typename To, typename From>
inline To bit_cast_memcpy(const From& src) noexcept
{
    static_assert(sizeof(To) == sizeof(From), "bit_cast requires same size types");
    static_assert(std::is_trivially_copyable<To>::value, "To must be trivially copyable");
    static_assert(std::is_trivially_copyable<From>::value, "From must be trivially copyable");
    To dst;
    std::memcpy(&dst, &src, sizeof(To));
    return dst;
}
}  // namespace detail
}  // namespace microfplib

#define MICROFPLIB_BIT_CAST(T, val) (::microfplib::detail::bit_cast_memcpy<T>(val))
#endif

// ==================== Compiler Hints & Optimizations ====================
// MICROFPLIB_ASSUME: Optimization hint that condition is always true
#if defined(__clang__)
#define MICROFPLIB_ASSUME(cond) __builtin_assume(cond)
#elif defined(_MSC_VER)
#define MICROFPLIB_ASSUME(cond) __assume(cond)
#elif defined(__GNUC__) && __GNUC__ >= 13
#define MICROFPLIB_ASSUME(cond) __attribute__((assume(cond)))
#else
#define MICROFPLIB_ASSUME(cond)       \
    do                                \
    {                                 \
        if (!(cond))                  \
            MICROFPLIB_UNREACHABLE(); \
    } while (0)
#endif

// MICROFPLIB_FORCEINLINE: Strong inline hint for performance-critical code
#if defined(_MSC_VER)
#define MICROFPLIB_FORCEINLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define MICROFPLIB_FORCEINLINE __attribute__((always_inline)) inline
#else
#define MICROFPLIB_FORCEINLINE inline
#endif

// ==================== Overflow Detection Builtins ====================
// Check if compiler supports __builtin_add_overflow and __builtin_sub_overflow
#if defined(__has_builtin)
#if __has_builtin(__builtin_add_overflow) && __has_builtin(__builtin_sub_overflow) && \
    __has_builtin(__builtin_mul_overflow)
#define MICROFPLIB_HAS_BUILTIN_OVERFLOW 1
#else
#define MICROFPLIB_HAS_BUILTIN_OVERFLOW 0
#endif
#elif (defined(__GNUC__) && __GNUC__ >= 5) || (defined(__clang__) && __clang_major__ >= 3)
#define MICROFPLIB_HAS_BUILTIN_OVERFLOW 1
#else
#define MICROFPLIB_HAS_BUILTIN_OVERFLOW 0
#endif

#endif  // MICROFPLIB_COMPILER_FEATURES_HPP
