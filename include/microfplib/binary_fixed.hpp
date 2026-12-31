// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_BINARY_FIXED_HPP
#define MICROFPLIB_BINARY_FIXED_HPP
#include "detail/scalar.hpp"
#include <concepts>
#include "fixed_traits.hpp"
namespace microfplib
{
/// Binary fixed point with saturating arithmetic.
/// @tparam Rep Signed or unsigned storage up to 64 bits.
/// @tparam Bits Fractional width, zero through the number of nonsign bits.
template<std::integral Rep, int Bits = std::numeric_limits<Rep>::digits>
    requires(!std::same_as<Rep, bool> && sizeof(Rep) <= 8 && Bits < 64 && Bits >= 0 &&
             Bits <= std::numeric_limits<Rep>::digits)
class binary_fixed : public detail::scalar<binary_fixed<Rep, Bits>, Rep, (detail::word{1} << Bits)>
{
public:
    static constexpr int           fractional_bits = Bits;
    static constexpr std::uint64_t scale           = std::uint64_t{1} << Bits;
};
/// @tparam R Binary storage.
/// @tparam F Fractional bit count.
template<class R, int F>
struct is_fixed<binary_fixed<R, F>> : std::true_type
{
};
using uq8_8   = binary_fixed<std::uint16_t, 8>;
using uq16_16 = binary_fixed<std::uint32_t, 16>;
using uq0_16  = binary_fixed<std::uint16_t, 16>;
using q7      = binary_fixed<std::int8_t>;
using q15     = binary_fixed<std::int16_t>;
using q31     = binary_fixed<std::int32_t>;
using q63     = binary_fixed<std::int64_t>;
using q8_8    = binary_fixed<std::int16_t, 8>;
using q16_16  = binary_fixed<std::int32_t, 16>;
using q24_8   = binary_fixed<std::int32_t, 8>;
}  // namespace microfplib
#endif
