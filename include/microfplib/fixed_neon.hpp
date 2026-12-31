// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file fixed_neon.hpp
/// @brief NEON optimizations for Q15 samples (optional).
/// @details Provides NEON-specific functions for fixed-point arithmetic.

#pragma once

#ifndef MICROFPLIB_FIXED_NEON_HPP
#define MICROFPLIB_FIXED_NEON_HPP

#ifdef __ARM_NEON
#include <arm_neon.h>
#include "math.hpp"
#include <cstddef>
namespace microfplib::simd
{
/// @brief add neon on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void add_neon(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
{
    std::size_t i = 0;
    for (; count - i >= 8; i += 8)
    {
        alignas(16) std::int16_t left[8], right[8], result[8];
        for (std::size_t j = 0; j < 8; ++j)
        {
            left[j]  = a[i + j].raw_value();
            right[j] = b[i + j].raw_value();
        }
        vst1q_s16(result, vqaddq_s16(vld1q_s16(left), vld1q_s16(right)));
        for (std::size_t j = 0; j < 8; ++j)
            out[i + j] = q15::from_raw(result[j]);
    }
    for (; i < count; ++i)
        out[i] = a[i] + b[i];
}
/// @brief sub neon on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void sub_neon(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
{
    std::size_t i = 0;
    for (; count - i >= 8; i += 8)
    {
        alignas(16) std::int16_t left[8], right[8], result[8];
        for (std::size_t j = 0; j < 8; ++j)
        {
            left[j]  = a[i + j].raw_value();
            right[j] = b[i + j].raw_value();
        }
        vst1q_s16(result, vqsubq_s16(vld1q_s16(left), vld1q_s16(right)));
        for (std::size_t j = 0; j < 8; ++j)
            out[i + j] = q15::from_raw(result[j]);
    }
    for (; i < count; ++i)
        out[i] = a[i] - b[i];
}
// Vendor high-half multiplies round negative samples differently. Use the scalar contract.
/// @brief mul neon on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void mul_neon(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = a[i] * b[i];
}
/// @brief dot product neon on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param count Number of elements.
inline q15 dot_product_neon(const q15* a, const q15* b, std::size_t count) noexcept
{
    accumulator<q15> sum;
    for (std::size_t i = 0; i < count; ++i)
        if (!sum.try_mac(a[i], b[i]))
            return {};
    return sum.value();
}
/// @brief min neon on contiguous samples.
/// @param input Array of count samples.
/// @param count Number of elements.
inline q15 min_neon(const q15* input, std::size_t count) noexcept
{
    if (count == 0)
        return {};
    auto v = input[0];
    for (std::size_t i = 1; i < count; ++i)
        v = microfplib::min(v, input[i]);
    return v;
}
/// @brief max neon on contiguous samples.
/// @param input Array of count samples.
/// @param count Number of elements.
inline q15 max_neon(const q15* input, std::size_t count) noexcept
{
    if (count == 0)
        return {};
    auto v = input[0];
    for (std::size_t i = 1; i < count; ++i)
        v = microfplib::max(v, input[i]);
    return v;
}
/// @brief saturating add neon on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void saturating_add_neon(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
{
    add_neon(a, b, out, count);
}
}  // namespace microfplib::simd
#endif
#endif
