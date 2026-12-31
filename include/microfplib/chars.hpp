// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_CHARS_HPP
#define MICROFPLIB_CHARS_HPP
#include "limits.hpp"
#include <string_view>
namespace microfplib
{
/// Parse a complete signed decimal without whitespace or exponents.
/// @tparam T Destination format.
/// @param text Optional sign and at least one digit, with optional decimal point.
/// @param[out] out Unchanged on invalid syntax or out-of-range rounded count.
/// @param mode Rounding direction for inexact input.
template<fixed_point T>
constexpr bool from_chars(std::string_view text, T& out, rounding mode = rounding::toward_zero) noexcept
{
    using R = typename T::storage_type;
    using detail::word;
    if (text.empty())
    {
        return false;
    }
    const bool neg = text.front() == '-';
    if (neg || text.front() == '+')
    {
        text.remove_prefix(1);
    }
    if (text.empty() || text == "." || (neg && std::is_unsigned_v<R>))
    {
        return false;
    }
    const word     limit = detail::magnitude(neg ? std::numeric_limits<R>::min() : std::numeric_limits<R>::max());
    constexpr word scale = T::scale;
    const auto     point = text.find('.');
    const auto     whole = text.substr(0, point);
    word           count = 0;
    for (const char ch : whole)
    {
        if (ch < '0' || ch > '9')
        {
            return false;
        }
        const auto digit = static_cast<word>(ch - '0');
        if (count > UINT64_MAX / 10 || (count == UINT64_MAX / 10 && digit > UINT64_MAX % 10))
        {
            return false;
        }
        count = count * 10 + digit;
    }
    if (count > limit / scale)
    {
        return false;
    }
    count *= scale;
    // Evaluate the fractional digits from right to left. Each discarded
    // remainder contributes to the sticky bit for the final rounding decision.
    word fraction = 0;
    word guard    = 0;
    bool sticky   = false;
    if (point != std::string_view::npos)
    {
        for (auto i = text.size(); i > point + 1;)
        {
            const char ch = text[--i];
            if (ch < '0' || ch > '9')
            {
                return false;
            }
            auto n = detail::multiply(scale, static_cast<word>(ch - '0'));
            n.low += fraction;
            n.high += n.low < fraction;
            fraction = detail::divide(n, 10, false, rounding::toward_zero);
            sticky   = sticky || guard != 0;
            guard    = n.low - 10 * fraction;
        }
    }
    fraction = detail::rounded(fraction, guard * 2 + sticky, 20, neg, mode);
    if (fraction > limit - count)
    {
        return false;
    }
    out = T::from_raw(detail::narrow<R>(count + fraction, neg));
    return true;
}
/// @tparam T Source format.
/// @param[out] buffer Destination including space for a terminating null. Preserved on failure.
/// @param value Number to print.
/// @param precision Fractional digits from 0 to 63, or -1 for exact output without trailing zeros.
/// @param mode Rounding direction when a precision is supplied.
template<fixed_point T>
constexpr bool to_chars(std::span<char> buffer, T value, int precision = -1, rounding mode = rounding::nearest) noexcept
{
    if (precision < -1 || precision > 63)
    {
        return false;
    }
    constexpr detail::word scale = T::scale;
    const auto             n     = detail::magnitude(value.raw_value());
    const bool             neg   = value.raw_value() < 0;
    auto                   whole = n / scale;
    auto                   rem   = n % scale;
    char                   text[88]{};
    std::size_t            start = 22;
    std::size_t            end   = start;
    do
    {
        // Keep space for a possible carry and the sign.
        if (start <= 2)
        {
            return false;
        }
        text[--start] = static_cast<char>('0' + whole % 10);
        whole /= 10;
    } while (whole != 0);
    if (precision > 0 || (precision < 0 && rem != 0))
    {
        text[end++] = '.';
        for (int i = 0; precision < 0 ? rem != 0 : i < precision; ++i)
        {
            if (end >= sizeof(text) - 1)
            {
                return false;
            }
            auto part  = detail::multiply(rem, 10);
            char digit = '0';
            while (part.high != 0 || part.low >= scale)
            {
                part.high -= part.low < scale;
                part.low -= scale;
                ++digit;
            }
            text[end++] = digit;
            rem         = part.low;
        }
    }
    if (detail::rounded(0, rem, scale, neg, mode) != 0)
    {
        auto i = end;
        while (i > start)
        {
            auto& digit = text[--i];
            if (digit == '.')
            {
                continue;
            }
            if (digit != '9')
            {
                ++digit;
                break;
            }
            digit = '0';
            if (i == start)
            {
                text[--start] = '1';
                break;
            }
        }
    }
    if (neg)
    {
        text[--start] = '-';
    }
    if (buffer.size() <= end - start)
    {
        return false;
    }
    for (auto i = start; i <= end; ++i)
    {
        buffer[i - start] = text[i];
    }
    return true;
}
}  // namespace microfplib
#endif
