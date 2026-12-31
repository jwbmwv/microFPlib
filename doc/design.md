# Arithmetic design

A scalar owns one naturally aligned integer count. Each count represents
one unit divided by the format scale. Decimal scales are powers of ten.
Binary scales are powers of two through 2^63.

The implementation splits 64-bit factors into 32-bit halves for a portable
128-bit product. Mixed multiplication uses the exact numerator
`raw_a × raw_b × destination_scale` and denominator `scale_a × scale_b`.
Three 64-bit limbs hold the numerator. Signed magnitudes avoid negating
the most negative signed integer. Division selects a quotient before
rounding and narrowing. A sum that exceeds the three-limb capacity necessarily
exceeds the representable destination range.

A native accumulator checks each partial sum against its 64-bit limits.
The wide accumulator applies 128-bit limits, signed when either input is
signed. A failed update preserves the sum and sets a sticky overflow flag.
For Q63, two consecutive products of −1 by −1 exceed the positive limit.
The output may saturate even when accumulation succeeds.

The decimal parser evaluates digits from right to left and tracks discarded
remainders for directed and nearest rounding. The formatter advances the
remainder one decimal digit at a time. No floating-point conversion, heap,
locale or compiler-specific 128-bit type is required by either path.

## Vendor arithmetic

The adapters process Q15 samples. CMSIS conversion helpers rescale other
formats through `from_fixed`. Add and subtract copy raw counts into bounded
blocks of eight before calling vendor kernels. Exact in-place use and scalar
tails are supported. Multiplication uses scalar semantics to avoid a
one-count error when vendor high-half instructions round negative products
down. Reductions use the portable implementation. Empty reductions return
zero. Use the checked accumulator when an overflow must be reported.
