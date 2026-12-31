// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file fixed_cmsis.hpp
/// @brief CMSIS-DSP integration for Q15 samples (optional).
/// @details Provides functions for converting Q15 samples to CMSIS-DSP formats.

#pragma once

#ifndef MICROFPLIB_FIXED_CMSIS_HPP
#define MICROFPLIB_FIXED_CMSIS_HPP

#ifdef ARM_MATH_CM4
#include <arm_math.h>
#include "math.hpp"
#include <cstddef>
namespace microfplib::simd
{
/// @brief to cmsis q15 on contiguous samples.
/// @tparam T Source or destination fixed format.
/// @param input Array of count samples.
/// @param out Writable raw Q15 samples.
/// @param count Number of elements.
template<class T>
inline void to_cmsis_q15(const T* input, q15_t* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = q15::from_fixed(input[i]).raw_value();
}
/// @brief from cmsis q15 on contiguous samples.
/// @tparam T Source or destination fixed format.
/// @param input Raw Q15 array.
/// @param out Writable array of count samples.
/// @param count Number of elements.
template<class T>
inline void from_cmsis_q15(const q15_t* input, T* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = T::from_fixed(q15::from_raw(input[i]));
}
/// @brief add cmsis on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void add_cmsis(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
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
        arm_add_q15(left, right, result, 8);
        for (std::size_t j = 0; j < 8; ++j)
            out[i + j] = q15::from_raw(result[j]);
    }
    for (; i < count; ++i)
        out[i] = a[i] + b[i];
}
/// @brief sub cmsis on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void sub_cmsis(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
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
        arm_sub_q15(left, right, result, 8);
        for (std::size_t j = 0; j < 8; ++j)
            out[i + j] = q15::from_raw(result[j]);
    }
    for (; i < count; ++i)
        out[i] = a[i] - b[i];
}
// Vendor high-half multiplies round negative samples differently. Use the scalar contract.
/// @brief mul cmsis on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void mul_cmsis(const q15* a, const q15* b, q15* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = a[i] * b[i];
}
/// @brief dot product cmsis on contiguous samples.
/// @param a First array of count Q15 samples.
/// @param b Second array of count Q15 samples.
/// @param count Number of elements.
inline q15 dot_product_cmsis(const q15* a, const q15* b, std::size_t count) noexcept
{
    accumulator<q15> sum;
    for (std::size_t i = 0; i < count; ++i)
        if (!sum.try_mac(a[i], b[i]))
            return {};
    return sum.value();
}
/// @brief min cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param count Number of elements.
inline q15 min_cmsis(const q15* input, std::size_t count) noexcept
{
    if (count == 0)
        return {};
    auto v = input[0];
    for (std::size_t i = 1; i < count; ++i)
        v = microfplib::min(v, input[i]);
    return v;
}
/// @brief max cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param count Number of elements.
inline q15 max_cmsis(const q15* input, std::size_t count) noexcept
{
    if (count == 0)
        return {};
    auto v = input[0];
    for (std::size_t i = 1; i < count; ++i)
        v = microfplib::max(v, input[i]);
    return v;
}
/// @brief abs cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void abs_cmsis(const q15* input, q15* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = microfplib::abs(input[i]);
}
/// @brief negate cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void negate_cmsis(const q15* input, q15* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = -input[i];
}
/// @brief scale cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param factor Q15 multiplier or offset.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void scale_cmsis(const q15* input, q15 factor, q15* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = input[i] * factor;
}
/// @brief offset cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param factor Q15 multiplier or offset.
/// @param out Writable array of count samples, may alias an input exactly.
/// @param count Number of elements.
inline void offset_cmsis(const q15* input, q15 factor, q15* out, std::size_t count) noexcept
{
    for (std::size_t i = 0; i < count; ++i)
        out[i] = input[i] + factor;
}
/// @brief mean cmsis on contiguous samples.
/// @param input Array of count samples.
/// @param count Number of elements.
inline q15 mean_cmsis(const q15* input, std::size_t count) noexcept
{
    if (count == 0 || count > UINT32_MAX)
        return {};
    std::int64_t sum = 0;
    for (std::size_t i = 0; i < count; ++i)
        sum += input[i].raw_value();
    return q15::from_raw(static_cast<std::int16_t>(sum / static_cast<std::int64_t>(count)));
}
}  // namespace microfplib::simd
#endif
#endif
