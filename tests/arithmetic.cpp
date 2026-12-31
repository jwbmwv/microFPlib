// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/microfplib.hpp>
#include <cmath>
#include <limits>
#include <random>
using namespace microfplib;
using dec   = fixed<std::int64_t, 9>;
using money = fixed<std::int32_t, 2>;
using q     = q16_16;
static_assert(saturating_mul(dec(4), dec(4)) == dec(16));
static_assert(dec(16) / dec(4) == dec(4));
static_assert(dec::from_raw(INT64_MIN) / dec(-1) == dec::from_raw(INT64_MAX));
static_assert(dec::from_raw(INT64_MAX) + dec(1) == dec::from_raw(INT64_MAX));
static_assert(-dec::from_raw(INT64_MIN) == dec::from_raw(INT64_MAX));
static_assert(dec(1e100) == dec::from_raw(INT64_MAX));
static_assert(dec(-1e100) == dec::from_raw(INT64_MIN));
static_assert(fixed<std::int8_t, 2>(2, -100).raw_value() == 100);
static_assert(fixed<std::uint8_t, 2>(-1).raw_value() == 0);
static_assert(fixed<std::uint64_t, 19>(1).raw_value() == 10000000000000000000ULL);
static_assert(std::is_same_v<q, binary_fixed<std::int32_t, 16>>);
static_assert(q::from_fixed(money(-3)).raw_value() == -196608);
static_assert(money::from_fixed(q::from_raw(98304)) == money(1.5));
static_assert(q::from_fixed(q63::from_raw(INT64_MIN)).raw_value() == -65536);
static_assert(q63::from_fixed(q::from_raw(INT32_MAX)).raw_value() == INT64_MAX);
static_assert((q::from_raw(65536) * q::from_raw(131072)).raw_value() == 131072);
static_assert(floor(money(-1.5)) == money(-2) && ceil(money(-1.5)) == money(-1));
static_assert(round(money(-1.5)) == money(-2) && trunc(money(-1.5)) == money(-1));
static_assert(sqrt(dec(16)) == dec(4) && hypot(dec(3), dec(4)) == dec(5));
static_assert(lerp(dec::from_raw(INT64_MIN), dec::from_raw(INT64_MAX), dec(0.5)).raw_value() == -1);
static_assert(reciprocal_sqrt(dec(4)) == dec(0.5));
static_assert(clamp(money(-2), money(-1), money(1)) == money(-1));
static_assert(abs(q31::from_raw(INT32_MIN)).raw_value() == INT32_MAX);
static_assert(sign(money(-1)) == -1);
constexpr bool checked()
{
    q result = q::from_raw(100);
    if (q::try_divide(result, {}, result) || result.raw_value() != 100 || try_sqrt(-result, result) ||
        result.raw_value() != 100)
    {
        return false;
    }
    if (!q::try_from_ratio(-5, 2, result) || result.raw_value() != -163840)
    {
        return false;
    }
    if (!q::try_divide(q::from_raw(-1), q::from_raw(131072), result, rounding::nearest) || result.raw_value() != -1)
    {
        return false;
    }
    accumulator<q> sum;
    auto           low = q::from_raw(INT32_MIN);
    if (!sum.try_mac(low, low) || sum.try_mac(low, low) || sum.value().raw_value() != INT32_MAX)
    {
        return false;
    }
    sum.reset();
    money a[] = {money(0.5), money(0.5)};
    money b[] = {money::from_raw(1), money::from_raw(1)};
    money out{};
    return sum.value() == q{} && money::try_dot(a, b, out) && out.raw_value() == 1;
}
static_assert(checked());
/// @tparam T Fixed scalar format under test.
template<class T>
bool verify()
{
    using R         = typename T::storage_type;
    const auto low  = T::from_raw(std::numeric_limits<R>::min());
    const auto high = T::from_raw(std::numeric_limits<R>::max());
    auto       step = T::from_raw(1);
    if (high + step != high || low - step != low || high / T{} != high)
    {
        return false;
    }
    if (T::try_divide(high, T{}, step) || step.raw_value() != 1)
    {
        return false;
    }
#if defined(__SIZEOF_INT128__)
    using W              = std::conditional_t<std::is_signed_v<R>, __int128_t, __uint128_t>;
    const auto clamp_raw = [=](W n)
    {
        if (n < static_cast<W>(low.raw_value()))
        {
            return low;
        }
        if (n > static_cast<W>(high.raw_value()))
        {
            return high;
        }
        return T::from_raw(static_cast<R>(n));
    };
    std::mt19937_64 gen(12345);  // NOLINT(cert-msc32-c,cert-msc51-cpp) Reproducible test vectors.
    for (int i = 0; i < 10000; ++i)
    {
        const auto a = T::from_raw(static_cast<R>(gen()));
        const auto b = T::from_raw(static_cast<R>(gen()));
        const W x = static_cast<W>(a.raw_value());  // NOLINT(bugprone-signed-char-misuse,cert-str34-c) Sign-extend Q7.
        const W y = static_cast<W>(b.raw_value());  // NOLINT(bugprone-signed-char-misuse,cert-str34-c) Sign-extend Q7.
        const W scale = T::scale;
        if (a + b != clamp_raw(x + y) || a * b != clamp_raw(x * y / scale))
        {
            return false;
        }
        if (a - b != (!std::is_signed_v<R> && x < y ? low : clamp_raw(x - y)))
        {
            return false;
        }
        if (!y)
        {
            continue;
        }
        if (a / b != clamp_raw(x * scale / y))
        {
            return false;
        }
        const auto n   = x * scale;
        const auto rem = n % y;
        const bool neg = (x < 0) != (y < 0);
        const auto mag = [](W v) { return v < 0 ? -v : v; };
        for (auto mode : {rounding::nearest, rounding::toward_positive_infinity, rounding::toward_negative_infinity})
        {
            const bool adjust =
                rem && (mode == rounding::nearest ? 2 * mag(rem) >= mag(y)
                                                  : neg == (mode == rounding::toward_negative_infinity));
            T         out{};
            const int direction = neg ? -1 : 1;
            if (!T::try_divide(a, b, out, mode) || out != clamp_raw(n / y + (adjust ? direction : 0)))
            {
                return false;
            }
        }
    }
#endif
    return true;
}
int main()
{
    if (!(verify<fixed<std::int8_t, 1>>() && verify<fixed<std::uint8_t, 2>>() && verify<fixed<std::int16_t, 4>>() &&
          verify<fixed<std::uint16_t, 3>>() && verify<money>() && verify<fixed<std::uint32_t, 9>>() && verify<dec>() &&
          verify<fixed<std::uint64_t, 19>>() && verify<q7>() && verify<q15>() && verify<q31>() && verify<q63>() &&
          verify<q>() && verify<q8_8>() && verify<q24_8>() && verify<binary_fixed<std::int64_t, 0>>()))
    {
        return 1;
    }
    std::mt19937 gen(42);  // NOLINT(cert-msc32-c,cert-msc51-cpp) Reproducible test vectors.
    for (int i = 0; i < 10000; ++i)
    {
        const auto   x = q::from_raw(static_cast<std::int32_t>(gen()));
        const auto   y = q::from_raw(static_cast<std::int32_t>(gen()));
        const double a = x.to_double();
        const double b = y.to_double();
        if (std::abs(sin(x).to_double() - std::sin(a)) > 1.0 / q::scale ||
            std::abs(cos(x).to_double() - std::cos(a)) > 1.0 / q::scale ||
            std::abs(atan2(y, x).to_double() - std::atan2(b, a)) > 1.0 / q::scale)
        {
            return 2;
        }
        if (a > 0 && std::abs(log2(x).to_double() - std::log2(a)) > 1.01 / q::scale)
        {
            return 3;
        }
        const auto power = q::from_raw(x.raw_value() >> 11);
        const auto ref   = std::exp2(power.to_double());
        if (power.to_double() < 15 && std::abs(exp2(power).to_double() - ref) > 1.0 / q::scale + ref * 2e-8)
        {
            return 4;
        }
    }
}
