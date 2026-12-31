// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/microfplib.hpp>
using namespace microfplib;
/// @param text Input decimal bytes.
/// @param length Input byte count.
/// @param[out] buffer Output region, unchanged on failure.
/// @param capacity Capacity including null terminator.
/// @return True if parsing, arithmetic, and formatting succeeded.
extern "C" bool convert_measurement(const char* text, std::size_t length, char* buffer, std::size_t capacity) noexcept
{
    q16_16 value{};
    if (!from_chars({text, length}, value, rounding::nearest))
    {
        return false;
    }
    const auto gain   = q15::from_raw(24576);
    const auto result = multiply_as<q16_16>(gain, value);
    return to_chars({buffer, capacity}, result, 4);
}
