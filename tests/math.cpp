// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/geometry.hpp>
#include <cmath>
#include <iostream>
using namespace microfplib;
using F = fixed<std::int32_t, 6>;
static_assert(cbrt(F(-8)) == F(-2));
static_assert(fmod(F(-5), F(2)) == F(-1));
static_assert(geometry::wrap_angle(F(0)) == F{});
static_assert(log(F(1)) == F{});
static_assert(pow(F(2), F(3)) == F(8));
static_assert(exp2(F(-1)) == F(0.5));
static_assert(exp(F(0)) == F(1));
static_assert(acos(F(1)) == F{});
static_assert(reciprocal_sqrt(F(0.25)) == F(2));
/// @param actual Fixed-point approximation.
/// @param expected Floating-point reference.
/// @param tolerance Maximum absolute error.
bool close(F actual, double expected, double tolerance = 0.000003)
{
    if (std::abs(actual.to_double() - expected) <= tolerance)
    {
        return true;
    }
    std::cerr << "actual " << actual.to_double() << " expected " << expected << '\n';
    return false;
}
int main()
{
    for (int i = -4000; i <= 4000; ++i)
    {
        const auto x = F::from_raw(i * 1000);
        const auto v = x.to_double();
        if (!close(sin(x), std::sin(v)) || !close(cos(x), std::cos(v)) || !close(atan(x), std::atan(v)) ||
            !close(tanh(x), std::tanh(v)))
        {
            return 1;
        }
        if (std::abs(v) <= 1 && (!close(asin(x), std::asin(v)) || !close(acos(x), std::acos(v))))
        {
            return 2;
        }
        if (!close(exp(x), std::exp(v)) || !close(sinh(x), std::sinh(v)) || !close(cosh(x), std::cosh(v)))
        {
            return 3;
        }
        if (v > 0 && (!close(log(x), std::log(v)) || !close(log10(x), std::log10(v)) ||
                      !close(pow(x, F(1.5)), std::pow(v, 1.5)) || !close(reciprocal_sqrt(x), 1 / std::sqrt(v))))
        {
            return 4;
        }
        if (std::abs(std::cos(v)) > 0.1 && !close(tan(x), std::tan(v)))
        {
            return 5;
        }
        if (!close(degrees(x), v * 180 / std::acos(-1.0)) || !close(radians(x), v * std::acos(-1.0) / 180))
        {
            return 6;
        }
    }
}
