// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <zephyr/kernel.h>
#include <microfplib/microfplib.hpp>
using namespace microfplib;
namespace
{
/// @tparam T Scalar being measured.
/// @param n Numerator in thousandths.
template<class T>
constexpr T sample(int n)
{
    if constexpr (std::is_same_v<T, float>)
        return n / 1000.0F;
    else
    {
        T x;
        T::try_from_ratio(n, 1000, x, rounding::nearest);
        return x;
    }
}
/// @tparam T Scalar under test.
/// @tparam Operation Arithmetic operation.
/// @param name Format name.
/// @param label Operation name.
/// @param op Binary callable.
/// @param reference Exact mathematical result for inputs 0.25 and 0.625.
template<class T, class Operation>
[[gnu::noinline]] void benchmark(const char* name, const char* label, Operation op, double reference)
{
    T             x = sample<T>(250);
    T             y = sample<T>(625);
    T             result{};
    std::uint32_t total = 0;
    std::uint32_t worst = 0;
    for (int run = 0; run < 16; ++run)
    {
        const auto start = k_cycle_get_32();
        for (int i = 0; i < 64; ++i)
        {
            asm volatile("" : "+m"(x), "+m"(y));
            result = op(x, y);
            asm volatile("" : : "m"(result));
        }
        const auto elapsed = k_cycle_get_32() - start;
        if (elapsed > worst)
            worst = elapsed;
        total += elapsed;
    }
    double actual{};
    if constexpr (std::is_same_v<T, float>)
        actual = result;
    else
        actual = result.to_double();
    const auto error     = actual > reference ? actual - reference : reference - actual;
    const auto magnitude = reference < 0 ? -reference : reference;
    printk("%s %s ticks/1024=%u worst_batch64=%u error_micro=%u relative_ppm=%u\n", name, label,
           static_cast<unsigned>(total), static_cast<unsigned>(worst), static_cast<unsigned>(error * 1e6 + 0.5),
           static_cast<unsigned>(error / magnitude * 1e6 + 0.5));
}
/// @tparam T Scalar being measured.
/// @param name Format for the console report.
template<class T>
void measure(const char* name)
{
    benchmark<T>(name, "add", [](T a, T b) { return a + b; }, 0.875);
    benchmark<T>(name, "subtract", [](T a, T b) { return a - b; }, -0.375);
    benchmark<T>(name, "multiply", [](T a, T b) { return a * b; }, 0.15625);
    benchmark<T>(name, "divide", [](T a, T b) { return a / b; }, 0.4);
    benchmark<T>(
        name, "fma",
        [](T a, T b)
        {
            if constexpr (std::is_same_v<T, float>)
                return __builtin_fmaf(a, b, a);
            else
                return microfplib::fma(a, b, a);
        },
        0.40625);
    benchmark<T>(
        name, "sqrt",
        [](T a, T)
        {
            if constexpr (std::is_same_v<T, float>)
                return __builtin_sqrtf(a);
            else
                return microfplib::sqrt(a);
        },
        0.5);
    constexpr T   matrix[3][3] = {{sample<T>(708), sample<T>(-116), sample<T>(87)},
                                  {sample<T>(31), sample<T>(827), sample<T>(-51)},
                                  {sample<T>(-79), sample<T>(143), sample<T>(654)}};
    T             input[]      = {sample<T>(321), sample<T>(-479), sample<T>(556)};
    T             out[3]{};
    constexpr int count = 1000;
    auto          start = k_cycle_get_32();
    for (int i = 0; i < count; ++i)
    {
        // Keep inputs opaque and force each complete result to be materialized.
        asm volatile("" : "+m"(input));
        for (int row = 0; row < 3; ++row)
        {
            if constexpr (std::is_same_v<T, float>)
            {
                out[row] = 0;
                for (int j = 0; j < 3; ++j)
                    out[row] += matrix[row][j] * input[j];
            }
            else if (!T::try_dot(matrix[row], input, out[row], rounding::nearest))
            {
                printk("accumulator overflow\n");
                return;
            }
        }
        asm volatile("" : : "m"(out));
    }
    auto          ticks       = k_cycle_get_32() - start;
    constexpr int reference[] = {708 * 321 + 116 * 479 + 87 * 556, 31 * 321 - 827 * 479 - 51 * 556,
                                 -79 * 321 - 143 * 479 + 654 * 556};
    int           error       = 0;
    for (int i = 0; i < 3; ++i)
    {
        double val;
        if constexpr (std::is_same_v<T, float>)
            val = out[i];
        else
            val = out[i].to_double();
        const auto diff = val * 1000000 - reference[i];
        const auto e    = static_cast<int>((diff < 0 ? -diff : diff) + 0.5);
        if (e > error)
            error = e;
    }
    printk("%s ticks/1000=%u max_error_micro_units=%d\n", name, static_cast<unsigned>(ticks), error);
}
}  // namespace
int main()
{
    printk("timer Hz=%u\n", static_cast<unsigned>(sys_clock_hw_cycles_per_sec()));
    measure<q7>("Q7");
    measure<q63>("Q63");
    measure<fixed<std::int32_t, 3>>("decimal3");
    measure<q15>("Q15");
    measure<q31>("Q31");
    measure<q16_16>("Q16.16");
    measure<float>("float");
    size_t unused = 0;
    if (!k_thread_stack_space_get(k_current_get(), &unused))
        printk("main unused stack=%u bytes\n", static_cast<unsigned>(unused));
    printk("benchmark complete\n");
    return 0;
}
