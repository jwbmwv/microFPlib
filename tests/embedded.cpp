// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/microfplib.hpp>
using namespace microfplib;
/// @param a First raw Q16.16 count.
/// @param b Second raw Q16.16 count.
extern "C" std::int32_t combine(std::int32_t a, std::int32_t b)
{
    const auto x = q16_16::from_raw(a);
    const auto y = q16_16::from_raw(b);
    return ((x + y) - (x * y)).raw_value();
}
/// @param a Raw Q63 numerator.
/// @param b Raw Q63 denominator.
extern "C" std::int64_t quotient(std::int64_t a, std::int64_t b)
{
    return (q63::from_raw(a) / q63::from_raw(b)).raw_value();
}
/// @param a First signed raw count.
/// @param b Second signed raw count.
extern "C" std::int16_t add_samples(std::int16_t a, std::int16_t b)
{
    return (q15::from_raw(a) + q15::from_raw(b)).raw_value();
}
/// @param a First unsigned raw count.
/// @param b Second unsigned raw count.
extern "C" std::uint16_t subtract_samples(std::uint16_t a, std::uint16_t b)
{
    using sample = fixed<std::uint16_t, 2>;
    return (sample::from_raw(a) - sample::from_raw(b)).raw_value();
}
int main()
{
    return static_cast<int>(add_samples(32767, 1) != 32767 || subtract_samples(0, 1) != 0 ||
                            combine(65536, 32768) != 65536 || quotient(1, 2) != (INT64_C(1) << 62));
}
