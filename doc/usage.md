# Fixed-point usage guide

Include `<microfplib/microfplib.hpp>` for all portable functions. Individual
headers can be used to limit the API visible in a translation unit.

| Header | Public interface |
|---|---|
| `fixed.hpp` | Decimal counts with a compile-time number of decimal places |
| `binary_fixed.hpp` | Signed or unsigned binary counts |
| `limits.hpp` | `fixed_point`, `is_fixed_v`, `is_binary_fixed`, `fixed_point_traits`, `std::numeric_limits` |
| `constants.hpp` | `pi_v<T>`, `e_v<T>`, `sqrt2_v<T>` rounded to nearest and saturated |
| `mixed.hpp` | Mixed-format operations and fused multiply-add |
| `accumulator.hpp` | Checked accumulation of products and squares |
| `chars.hpp` | Decimal parsing and formatting |
| `math.hpp` | Scalar utilities, roots, interpolation and Q16.16 math |
| `fixed_ops.hpp` | Generic elementary math and angle conversion |
| `geometry.hpp` | Angular functions in `microfplib::geometry` |
| `fixed_cmsis.hpp`, `fixed_neon.hpp` | Optional Q15 vendor adapters |

## Limits and traits

Use `lowest()` for the lower endpoint and `max()` for the upper endpoint.
Both `min()` and `epsilon()` represent one positive raw step. Saturation
prevents wraparound. Constants that exceed a normalized format's upper
bound will clamp. Choose Q16.16 for angles that must include pi.

## Choosing arithmetic

Ordinary operators saturate. Use checked addition, subtraction and
multiplication to detect clipping. Their output can alias an operand.
A discarded fractional part alone does not count as overflow. Checked
division fails only on a zero divisor. `divide_as<D>` uses ordinary
division semantics including the endpoint for a zero divisor.

```cpp
#include <microfplib/microfplib.hpp>
using namespace microfplib;
constexpr auto gain = q15::from_raw(16384);
constexpr auto reading = q16_16::from_raw(3 * 65536);
constexpr auto scaled = multiply_as<q16_16>(gain, reading);
static_assert(scaled.raw_value() == 98304);
```

For a dot product, pass two `std::span<const T>` inputs with their
respective scalar types and a destination reference to `dot_as<D>`.
Use `wide_accumulator<A,B>` when data arrives one sample at a time.

## Decimal text

The parser takes a `std::string_view` and requires at least one ASCII digit.
It accepts `+.5` and `2.`. Whitespace, exponents, thousands separators,
embedded nulls and a minus sign on unsigned input are rejected. Parsing
defaults to rounding toward zero. Exact halfway cases in nearest mode
round away from zero. Arbitrarily long input consumes constant stack
space and time proportional to its length.

Formatting takes a writable `std::span<char>`, including space for a null
terminator. A precision of −1 emits the exact finite decimal expansion,
with no trailing fractional zeros. A precision of 0 through 63 prints
that many fractional digits and defaults to nearest rounding. An 88-byte
array accommodates all supported formats and precisions. A short buffer,
invalid precision, invalid input or rounded result outside the range
returns false without changing the destination.
