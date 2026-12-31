// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/binary_fixed.hpp>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <type_traits>

template<class Q, int FractionBits>
constexpr bool verify_format()
{
    using rep           = typename Q::storage_type;
    constexpr auto min  = std::numeric_limits<rep>::min();
    constexpr auto max  = std::numeric_limits<rep>::max();
    constexpr auto low  = Q::from_raw(min);
    constexpr auto high = Q::from_raw(max);
    constexpr auto half = Q::from_raw(static_cast<rep>(Q::scale / 2U));
    constexpr auto step = Q::from_raw(1);
    static_assert(Q::fractional_bits == FractionBits);
    static_assert(sizeof(Q) == sizeof(rep) && alignof(Q) == alignof(rep));
    static_assert(std::is_trivially_copyable_v<Q>);
    return low < high && (high + step) == high && (low - step) == low && (high - low) == high && (low + low) == low &&
           (-low) == high && (low * low) == high && (low * high) == -high &&
           (half * half).raw_value() == static_cast<rep>(Q::scale / 4U) && ((-step) * half).raw_value() == 0 &&
           (high * high).raw_value() == max - 1;
}

static_assert(verify_format<microfplib::q7, 7>());
static_assert(verify_format<microfplib::q15, 15>());
static_assert(verify_format<microfplib::q31, 31>());
static_assert(verify_format<microfplib::q63, 63>());

using microfplib::binary_rounding;
using microfplib::q15;
using microfplib::q31;
using microfplib::q63;
using microfplib::q7;

static_assert(q63::from_fixed(q7::from_raw(64)).raw_value() == (std::int64_t{1} << 62U));
static_assert(q31::from_fixed(q15::from_raw(-32768)).raw_value() == std::numeric_limits<std::int32_t>::min());
static_assert(q15::from_fixed(q15::from_raw(-2000)).raw_value() == -2000);
static_assert(q7::from_fixed(q15::from_raw(128)).raw_value() == 0);
static_assert(q7::from_fixed(q15::from_raw(128), binary_rounding::nearest).raw_value() == 1);
static_assert(q7::from_fixed(q15::from_raw(-128), binary_rounding::nearest).raw_value() == -1);
static_assert(q7::from_fixed(q15::from_raw(1), binary_rounding::toward_positive_infinity).raw_value() == 1);
static_assert(q7::from_fixed(q15::from_raw(-1), binary_rounding::toward_negative_infinity).raw_value() == -1);
static_assert(q7::from_fixed(q63::from_raw(std::numeric_limits<std::int64_t>::max()), binary_rounding::nearest)
                  .raw_value() == 127);

constexpr bool verify_ratios()
{
    q15 sample = q15::from_raw(42);
    if (q15::try_from_ratio(1, 0, sample) || sample.raw_value() != 42 || !q15::try_from_ratio(1, 3, sample) ||
        sample.raw_value() != 10922 || !q15::try_from_ratio(1, -3, sample, binary_rounding::toward_negative_infinity) ||
        sample.raw_value() != -10923 || !q15::try_from_ratio(1, 65536, sample, binary_rounding::nearest) ||
        sample.raw_value() != 1)
    {
        return false;
    }

    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    q63            wide{};
    return q63::try_from_ratio(min, min, wide) && wide.raw_value() == max && q63::try_from_ratio(min, 1, wide) &&
           wide.raw_value() == min && q63::try_from_ratio(-max, min, wide) && wide.raw_value() == max &&
           q63::try_from_ratio(1, min, wide) && wide.raw_value() == -1 && q63::try_from_ratio(0, min, wide) &&
           wide.raw_value() == 0;
}

static_assert(verify_ratios());

template<class Q>
constexpr bool verify_dot()
{
    using rep                 = typename Q::storage_type;
    constexpr auto half       = Q::from_raw(static_cast<rep>(Q::scale / 2U));
    constexpr auto step       = Q::from_raw(1);
    constexpr auto low        = Q::from_raw(std::numeric_limits<rep>::min());
    constexpr Q    halves[]   = {half, half};
    constexpr Q    steps[]    = {step, step};
    constexpr Q    negative[] = {-step, -step};
    constexpr Q    full[]     = {low, low};
    Q              out{};

    return Q::try_dot(halves, steps, out) && out == step && Q::try_dot(halves, negative, out) && out == -step &&
           Q::try_dot(std::span{halves}.first(1), std::span{negative}.first(1), out, binary_rounding::nearest) &&
           out == -step && !Q::try_dot(halves, {}, out) && out == -step && Q::try_dot(full, full, out) &&
           out.raw_value() == std::numeric_limits<rep>::max() && Q::try_dot({}, {}, out) && out.raw_value() == 0;
}

static_assert(verify_dot<q7>());
static_assert(verify_dot<q15>());

constexpr bool verify_q31_dot_limit()
{
    constexpr auto low         = q31::from_raw(std::numeric_limits<std::int32_t>::min());
    constexpr auto high        = q31::from_raw(std::numeric_limits<std::int32_t>::max());
    constexpr q31  lhs[]       = {low, low, low};
    constexpr q31  overflow[]  = {low, low, high};
    constexpr q31  reordered[] = {low, high, low};
    auto           out         = q31::from_raw(42);
    return !q31::try_dot(lhs, overflow, out) && out.raw_value() == 42 && q31::try_dot(lhs, reordered, out) &&
           out == high;
}

static_assert(verify_q31_dot_limit());

int main()
{
    for (int a = -128; a < 128; ++a)
    {
        for (int b = -128; b < 128; ++b)
        {
            const auto lhs = microfplib::q7::from_raw(static_cast<std::int8_t>(a));
            const auto rhs = microfplib::q7::from_raw(static_cast<std::int8_t>(b));
            if ((lhs + rhs).raw_value() != std::clamp(a + b, -128, 127) ||
                (lhs - rhs).raw_value() != std::clamp(a - b, -128, 127) ||
                (lhs * rhs).raw_value() != std::clamp((a * b) / 128, -128, 127))
            {
                return 1;
            }
            auto       ratio     = lhs;
            const bool converted = q7::try_from_ratio(a, b, ratio);
            if (b == 0 ? (converted || ratio != lhs)
                       : (!converted || ratio.raw_value() != std::clamp((a * 128) / b, -128, 127)))
            {
                return 2;
            }
        }
    }
}
