// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/microfplib.hpp>
#include <array>

#include <random>
using namespace microfplib;
using Q = q16_16;
using D = fixed<std::int32_t, 2>;
using U = fixed<std::uint64_t, 19>;
static_assert(fixed_point<Q> && fixed_point<D> && !fixed_point<double>);
static_assert(fixed_point_traits<uq0_16>::fractional_digits == 16);
static_assert(std::numeric_limits<Q>::lowest().raw_value() == INT32_MIN);
static_assert(std::numeric_limits<Q>::max().raw_value() == INT32_MAX);
static_assert(std::numeric_limits<Q>::epsilon().raw_value() == 1);
static_assert(pi_v<Q>.raw_value() == 205887 && e_v<D>.raw_value() == 272);
static_assert((uq0_16::from_raw(32768) * uq0_16::from_raw(32768)).raw_value() == 16384);
static_assert((uq0_16::from_raw(32768) / uq0_16::from_raw(32768)).raw_value() == 65535);
static_assert(add_as<D>(q15::from_raw(16384), D(2)) == D(2.5));
static_assert(subtract_as<Q>(D(2), q15::from_raw(16384)).raw_value() == 98304);
static_assert(multiply_as<Q>(q15::from_raw(16384), D(3)).raw_value() == 98304);
static_assert(divide_as<D>(q15::from_raw(16384), D(2)) == D(0.25));
static_assert(fma(D(400000), D(100), D(-20000000)) == D(20000000));
static_assert(reciprocal_sqrt(D(2)).raw_value() == 70);
static_assert(fma(q63::from_raw(INT64_MIN), q63::from_raw(INT64_MIN), q63::from_raw(INT64_MIN)) == q63{});
constexpr bool boundaries()
{
    Q          out = Q::from_raw(42);
    const auto hi  = std::numeric_limits<Q>::max();
    const auto lo  = std::numeric_limits<Q>::lowest();
    if (Q::try_add(hi, out, out) || Q::try_subtract(lo, out, out) || Q::try_multiply(hi, hi, out) ||
        out.raw_value() != 42)
    {
        return false;
    }
    if (!Q::try_multiply(Q::from_raw(-1), Q::from_raw(32768), out, rounding::nearest) || out.raw_value() != -1)
    {
        return false;
    }
    q63  values[] = {q63::from_raw(INT64_MIN), q63::from_raw(INT64_MIN)};
    auto result   = q63::from_raw(23);
    if (q63::try_dot(values, values, result) || result.raw_value() != 23)
    {
        return false;
    }
    accumulator<q63> sum;
    if (!sum.try_square(values[0]) || sum.try_square(values[1]) || !sum.overflowed() ||
        sum.value().raw_value() != INT64_MAX)
    {
        return false;
    }
    sum.reset();
    if (sum.overflowed() || sum.value() != q63{})
    {
        return false;
    }
    D   a[] = {D(3), D(2)};
    q15 b[] = {q15::from_raw(16384), q15::from_raw(-8192)};
    if (!dot_as<Q>(std::span<const D>(a), std::span<const q15>(b), out) || out.raw_value() != 65536)
    {
        return false;
    }
    char buf[32]{};
    if (!from_chars("-32768", out) || out != lo || from_chars("32768", out) || from_chars("1.2.3", out) || out != lo)
    {
        return false;
    }
    if (!from_chars("+1.5", out) || !to_chars(buf, out) || std::string_view(buf) != "1.5")
    {
        return false;
    }
    if (to_chars(std::span<char>(buf, 3), out) || std::string_view(buf) != "1.5")
    {
        return false;
    }
    if (!to_chars(buf, D::from_raw(999), 1) || std::string_view(buf) != "10.0")
    {
        return false;
    }
    D decimal{};
    return from_chars("-.005", decimal, rounding::nearest) && decimal.raw_value() == -1;
}
static_assert(boundaries());
/// Exercise exact decimal ties, extreme counts, and output preservation.
constexpr bool conversions()
{
    using unsigned_counts = fixed<std::uint64_t, 0>;
    unsigned_counts high{};
    if (!from_chars("18446744073709551615", high) || high.raw_value() != UINT64_MAX ||
        from_chars("18446744073709551615.5", high, rounding::nearest) || high.raw_value() != UINT64_MAX)
    {
        return false;
    }
    D out(1);
    if (from_chars("", out) || from_chars(".", out) || from_chars("+", out) || from_chars(" 1", out) ||
        from_chars("4e2", out) || out != D(1))
    {
        return false;
    }
    if (!from_chars("-1.234999999999999999999999999999999", out, rounding::nearest) || out.raw_value() != -123 ||
        !from_chars("-1.230000000000000000000000000000001", out, rounding::toward_negative_infinity) ||
        out.raw_value() != -124)
    {
        return false;
    }
    char text[88]{};
    if (!to_chars(text, D(-1.5), 0) || std::string_view(text) != "-2" || to_chars(text, out, 64))
    {
        return false;
    }
    q63 value{};
    if (!to_chars(text, q63::from_raw(1)) || std::string_view(text).size() != 65 || !from_chars(text, value) ||
        value.raw_value() != 1)
    {
        return false;
    }
    auto negative  = q63::from_raw(INT64_MIN);
    q63  samples[] = {negative};
    if (!q63::try_dot(samples, samples, value) || value.raw_value() != INT64_MAX)
    {
        return false;
    }
    accumulator<q15> sum;
    return sum.try_square(q15::from_raw(16384)) && sum.value<Q>().raw_value() == 16384;
}
static_assert(conversions());
/// @tparam T Scalar format under test.
/// @param gen Deterministic sample generator.
template<class T>
bool roundtrip(std::mt19937_64& gen)
{
    using R = typename T::storage_type;
    for (int i = 0; i < 3000; ++i)
    {
        auto x = T::from_raw(static_cast<R>(gen()));
        if (i == 0)
        {
            x = std::numeric_limits<T>::max();
        }
        if (i == 1)
        {
            x = std::numeric_limits<T>::lowest();
        }
        char text[88];
        T    y{};
        if (!to_chars(text, x) || !from_chars(text, y) || x != y)
        {
            return false;
        }
    }
    return true;
}
/// @tparam T Small fixed-point type to check exhaustively.
template<class T>
bool exhaustive()
{
    using R          = typename T::storage_type;
    constexpr int lo = +std::numeric_limits<R>::min();
    constexpr int hi = std::numeric_limits<R>::max();
    for (int i = lo; i <= hi; ++i)
    {
        for (int j = lo; j <= hi; ++j)
        {
            const auto a     = T::from_raw(static_cast<R>(i));
            const auto b     = T::from_raw(static_cast<R>(j));
            const auto check = [](int ref, bool ok, T out)
            { return ok == (ref >= lo && ref <= hi) && out.raw_value() == (ok ? ref : 17); };
            auto out = T::from_raw(17);
            auto ok  = T::try_add(a, b, out);
            if (!check(i + j, ok, out))
            {
                return false;
            }
            out = T::from_raw(17);
            ok  = T::try_subtract(a, b, out);
            if (!check(i - j, ok, out))
            {
                return false;
            }
            out = T::from_raw(17);
            ok  = T::try_multiply(a, b, out);
            if (!check(i * j / static_cast<int>(T::scale), ok, out))
            {
                return false;
            }
        }
    }
    return true;
}
int main()
{
    if (!boundaries() || !conversions())
    {
        return 3;
    }
    std::mt19937_64 gen(714);  // NOLINT(cert-msc32-c,cert-msc51-cpp) Reproducible test vectors.
    if (!roundtrip<Q>(gen) || !roundtrip<q63>(gen) || !roundtrip<U>(gen) || !roundtrip<uq0_16>(gen) ||
        !roundtrip<uq16_16>(gen) || !roundtrip<fixed<std::uint64_t, 0>>(gen))
    {
        return 1;
    }
    if (!exhaustive<q7>() || !exhaustive<binary_fixed<std::uint8_t, 8>>() || !exhaustive<fixed<std::int8_t, 1>>())
    {
        return 2;
    }
}
