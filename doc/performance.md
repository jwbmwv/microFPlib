# Accuracy and resource measurement

## Numerical behavior

Basic arithmetic, fused multiply-add and mixed-format conversion use integer
intermediates. Rounding toward zero discards less than one raw step before
saturation. Nearest rounding loses at most half a step, with ties away from
zero. Integer square root, cube root and reciprocal square root truncate
the mathematical result before clipping.

Trigonometric and logarithmic functions are approximations. Angles use
radians. Generic sine, cosine and tangent use 32 CORDIC iterations and a
period rounded to 32 fractional bits. Very large angles accumulate period
error. Reduce them close to the principal interval at the source when
possible. Generic logarithms use normalized repeated squaring. The generic
exponential uses range reduction and a 13-term series for the fractional
exponent. The working format has 32 fractional bits, so wider output
formats cannot recover additional precision. Q16.16 has specialized
trigonometry and base-two functions. Negative results returned in unsigned
formats saturate at zero.

| Function | Domain and behavior |
|---|---|
| `atan2(y,x)` | Principal angle, zero at the origin |
| `asin`, `acos` | Clamp input to [−1,1] |
| `tan` | Avoid arguments near odd multiples of pi/2 |
| `log`, `log2`, `log10` | Positive inputs, otherwise the lower endpoint |
| `pow` | Positive base, zero exponent returns saturated one, other nonpositive bases return zero |
| `fmod` | Truncated quotient remainder, zero for a zero divisor |
| `sqrt`, `reciprocal_sqrt` | Nonpositive arguments return zero |

The host test in `tests/math.cpp` compares a six-place decimal format
with standard math functions over 8,001 samples from −4 to 4. It checks
absolute error against 0.000003 for the applicable domains, skipping tangent
where the absolute cosine is at most 0.1. The Q16.16 tests use 10,000
deterministic random inputs. These are sampled tolerances, not universal
error bounds.

## Target measurements

Run `bash benchmarks/resources.sh` at the repository root with GNU Arm
Embedded tools installed. Inspect the `.size`, `.su` and `.helpers` files
in `build/resources`. The script compiles scalar and text-conversion probes
for Cortex-M0+, M3, M4 and M33 with size optimization. It rejects unresolved
floating-point arithmetic and conversion helpers. Integer division helpers
can still be present, especially on M0+. Object size excludes linked
helpers. A single function's stack frame excludes its callees and interrupts.

The Zephyr benchmark reports timer ticks, maximum observed batch duration,
absolute error and relative error. Physical timing depends on clock speed,
cache, interrupts, compiler flags, CPU and FPU configuration. Emulator
timing cannot establish worst-case execution time on a physical target.
