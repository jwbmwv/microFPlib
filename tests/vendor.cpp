// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/fixed_cmsis.hpp>
#include <microfplib/fixed_neon.hpp>
#if defined(ARM_MATH_CM4) || defined(__ARM_NEON)
using namespace microfplib;
int main()
{
    q15 a[17], b[17], result[17];
    for (int i = 0; i < 17; ++i)
    {
        a[i] = q15::from_raw(static_cast<std::int16_t>(i % 2 == 0 ? 30000 : -30000));
        b[i] = q15::from_raw(static_cast<std::int16_t>(i % 3 == 0 ? 24000 : -24000));
    }
#ifdef ARM_MATH_CM4
    simd::add_cmsis(a, b, result, 17);
#else
    simd::add_neon(a, b, result, 17);
#endif
    for (int i = 0; i < 17; ++i)
        if (result[i] != a[i] + b[i])
            return 1;
#ifdef ARM_MATH_CM4
    simd::sub_cmsis(b, a, result, 17);
#else
    simd::sub_neon(b, a, result, 17);
#endif
    for (int i = 0; i < 17; ++i)
        if (result[i] != b[i] - a[i])
            return 2;
#ifdef ARM_MATH_CM4
    using D         = fixed<std::int16_t, 2>;
    D     decimal[] = {D::from_raw(50), D::from_raw(-100)};
    q15_t raw[2];
    simd::to_cmsis_q15(decimal, raw, 2);
    if (raw[0] != 16384 || raw[1] != -32768)
        return 3;
    simd::from_cmsis_q15(raw, decimal, 2);
    if (decimal[0].raw_value() != 50 || decimal[1].raw_value() != -100)
        return 4;
#endif
    return 0;
}
#endif
