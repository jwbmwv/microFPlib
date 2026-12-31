# microFPlib

Header-only decimal and binary fixed-point arithmetic for C++20 projects. Public headers
live under `microfplib/`, and the scalar types live in namespace `microfplib`.
The scalar core has no dependency on the micro libraries or a vendor SDK.

## CMake

Use `add_subdirectory(microFPlib)` in a parent project, or install a configured
build with `cmake --install` and point `CMAKE_PREFIX_PATH` at the install prefix.

```cmake
find_package(microfplib CONFIG REQUIRED)
target_link_libraries(firmware PRIVATE microfplib::microfplib)
```

For Zephyr, add the repository as a west project or include it in
`EXTRA_ZEPHYR_MODULES`. Enable C++20 in the application.

The umbrella header also exposes `microfplib::version()` for compile-time access to
the major, minor, and patch numbers and the release string.

## Scalar representation

Include `<microfplib/microfplib.hpp>` for the scalar and saturating arithmetic.
For `microfplib::fixed<std::int16_t, 3>`, one unit is 1000 raw counts. Storage
uses the size and alignment of the integer representation. Use `from_raw()`
and `raw_value()` for integer-only encoding and decoding. Scalar
addition, subtraction, negation, multiplication and division saturate. Products
and quotients truncate toward zero. For 64-bit storage the implementation
uses portable double-word arithmetic before narrowing. Decimal floating-point
construction maps NaN to zero and clamps out-of-range values. Use integer
ratios for exact input without floating-point conversion.

Both families provide `from_fixed`, `try_from_ratio`, `try_divide`,
`to_float` and `to_double`. Checked division returns false on a zero divisor
and preserves the output. Ordinary division by zero returns the minimum
for a negative dividend and the maximum otherwise, including zero over zero.
Unsigned negative results clamp to zero.

## Binary Q formats

Include `<microfplib/binary_fixed.hpp>` or the umbrella header. The types
`microfplib::q7`, `q15`, `q31`, and `q63` use signed 8-, 16-, 32-, and 64-bit
storage with 7, 15, 31, and 63 fractional bits, respectively. Each represents
values from −1 to 1 minus one raw unit.

```cpp
constexpr auto half = microfplib::q15::from_raw(16384);
static_assert((half * half).raw_value() == 8192);
```

Construct from raw counts and recover them with `raw_value()`. Addition,
subtraction, negation, and multiplication saturate. Multiplication truncates
toward zero after scaling, so −1 multiplied by −1 saturates at the largest
positive value. Q63 multiplication uses portable integer limbs. When transferring raw samples to a vendor API, use the same binary
format on both sides.

### General binary formats

`binary_fixed<Rep, Bits>` accepts signed or unsigned integer storage through 64 bits.
The fractional width ranges from zero to the number of nonsign bits,
with a maximum of 63 so that the scale fits a 64-bit word. The sign
bit counts toward the integer width in the following aliases.

| Alias | Representation | Range | Raw counts per unit |
|---|---|---|---:|
| `uq0_16` | `binary_fixed<std::uint16_t, 16>` | [0, 1) | 65536 |
| `uq8_8` | `binary_fixed<std::uint16_t, 8>` | [0, 256) | 256 |
| `uq16_16` | `binary_fixed<std::uint32_t, 16>` | [0, 65536) | 65536 |
| `q8_8` | `binary_fixed<std::int16_t, 8>` | [−128, 128) | 256 |
| `q16_16` | `binary_fixed<std::int32_t, 16>` | [−32768, 32768) | 65536 |
| `q24_8` | `binary_fixed<std::int32_t, 8>` | [−8388608, 8388608) | 256 |

```cpp
using Q = microfplib::q16_16;
constexpr auto gain = Q::from_raw(98304);  // 1.5
constexpr auto input = Q::from_raw(2 * 65536);
static_assert((gain * input).raw_value() == 3 * 65536);
Q result{};
if (Q::try_divide(input, gain, result, microfplib::rounding::nearest))
{
    // 4/3 rounds to 87381 counts.
}
```

### Fixed-point conversions

Use `Destination::from_fixed(source)` to rescale between binary and decimal
formats. Inexact conversions truncate toward zero by default. Select
`binary_rounding::nearest` for ties away from zero, or use directed rounding
toward positive or negative infinity. Conversions saturate at the destination
limits.

```cpp
microfplib::q15 sample{};
if (microfplib::q15::try_from_ratio(512, 1024, sample))
{
    auto promoted = microfplib::q31::from_fixed(sample);
    // promoted represents 0.5.
}
```

`try_from_ratio` takes signed 64-bit counts and applies the same rounding
options without floating point. A zero denominator returns false and leaves
the output unchanged. An out-of-range ratio saturates and returns true.

### Checked arithmetic, traits and text

`T::try_add(a,b,out)`, `T::try_subtract(a,b,out)` and
`T::try_multiply(a,b,out,mode)` return false and preserve the destination
when the rounded result exceeds the storage range. Multiplication defaults
to truncation. Division and ratio construction preserve their saturating
overflow behavior and fail on a zero divisor.

```cpp
#include <microfplib/microfplib.hpp>
using Q = microfplib::q16_16;
static_assert(microfplib::fixed_point<Q>);
static_assert(microfplib::fixed_point_traits<Q>::fractional_digits == 16);
static_assert(std::numeric_limits<Q>::epsilon().raw_value() == 1);
static_assert(microfplib::pi_v<Q>.raw_value() == 205887);

bool double_sample(char (&buffer)[32])
{
    Q sample{}, result{};
    return microfplib::from_chars("23.625", sample)
        && Q::try_add(sample, sample, result)
        && microfplib::to_chars(buffer, result, 3); // "47.250"
}
```

`from_chars` accepts a complete decimal string with optional sign and decimal
point. `to_chars` writes a null-terminated string. Both are integer-only,
locale independent, allocation free and preserve the destination on failure.
See the [usage guide](doc/usage.md) for rounding and buffer sizes.

### Dot products and accumulators

`T::try_dot()` takes two equally sized spans of the same format.
Products accumulate without rescaling. Formats through 32 storage bits
use a checked 64-bit sum. Larger formats, including Q63, use a portable
128-bit sum. Empty inputs return zero. Length mismatch or accumulator
overflow preserves the output. Final rounding and saturation occur once.

For Q31, each raw product fits in 64 bits, but two products of −1 times −1
overflow the sum. Every partial sum in input order must fit, even when
later terms would cancel. A sufficient bound is that the sum of the
absolute raw products is at most `INT64_MAX`.

Use `microfplib::accumulator<T>` to stream products without scratch arrays.
Check each `try_mac(a,b)` result. A failed addition leaves the preceding sum
intact. Call `value(mode)` for the rounded, saturated scalar and `reset()` to
start again. `overflowed()` stays true after a failed update until reset.
`try_square(x)` accumulates a square. `wide_accumulator<A,B>` supports
mixed factors, optional product subtraction and `value<Output>()`.

Use `add_as<D>`, `subtract_as<D>`, `multiply_as<D>`, `divide_as<D>` or
`dot_as<D>` for mixed-format operations with one final conversion to D.
`fma(a,b,c,mode)` evaluates the product and addend before rounding.
The [design notes](doc/design.md) describe the intermediate widths.

## Math

`<microfplib/math.hpp>` provides `abs`, `min`, `max`, `clamp`, `sign`,
`floor`, `ceil`, `round`, `trunc`, `lerp`, `hypot`, `sqrt`, `try_sqrt`,
`reciprocal` and `reciprocal_sqrt`. Results saturate to the destination
format. Whole-unit rounding can saturate below +1 for normalized formats.
A negative square root returns zero or fails without changing the checked
output. Reciprocal square root compares integer squares against the exact scaled
bound and returns zero for nonpositive arguments. Interpolation clamps the weight
to [0,1] and truncates the step toward the start point.

The Q16.16 overloads in `<microfplib/q16_math.hpp>` use integer CORDIC for
`sin`, `cos`, `sincos` and `atan2` in radians. The origin maps to zero.
`exp2` uses binary factors and `log2` uses repeated squaring. These functions
are approximations. Nonpositive logarithm arguments return the lower endpoint.
The umbrella includes `fixed_ops.hpp` for generic trigonometric, inverse and
hyperbolic functions, `exp`, `exp2`, `log`, `log2`, `log10`, `pow`, `cbrt`,
`fmod`, `wrap_angle`, `degrees` and `radians`. See
[numerical accuracy](doc/performance.md) for precision and domain limits.

## Embedded targets

On 32-bit Arm DSP targets with ACLE support, runtime signed 32-bit addition
and subtraction use QADD and QSUB. Narrow storage uses SSAT or USAT. These
instructions can set the sticky APSR Q flag. Define `MICROFPLIB_PORTABLE`
consistently across the application to disable intrinsics. Constant evaluation
always uses portable arithmetic.

See the [Zephyr benchmark](benchmarks/zephyr/README.md) for a 3×3 calibration
workload comparing Q7, Q15, Q31, Q63, Q16.16, decimal and float.

## Tests

Run `cmake --preset host-debug`, `cmake --build --preset host-debug`, and
`ctest --preset host-debug`.


Generate the API reference with `doxygen Doxyfile`. The CI reports include
Doxygen HTML, host line and branch coverage, Arm object sizes, stack frames
and unresolved helper symbols. Each header is compiled independently.

## License

First-party code is licensed exclusively under the [Apache License 2.0](LICENSE).
See [NOTICE](NOTICE) for attribution and [AI_DISCLOSURE.md](AI_DISCLOSURE.md)
for information about AI-assisted development.
