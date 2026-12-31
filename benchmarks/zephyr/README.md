# Calibration benchmark

The application compares Q7, Q15, Q31, Q63, Q16.16, three-place decimal
and float. Each format runs addition, subtraction, multiplication, division,
fused multiply-add and square root using 0.25 and 0.625 as applicable.
Each line reports elapsed ticks over 16 batches of 64 operations, the
longest observed batch, absolute error in millionths and relative error
in parts per million. Timings include loop overhead. The longest observed
batch is a sample, not a worst-case guarantee.

The application then applies the same 3×3 calibration matrix to a three-axis
sample 1,000 times per format. It reports elapsed hardware timer ticks,
the timer frequency, and the largest absolute component error rounded to
millionths. The exact reference uses integer thousandths for each input
and coefficient. Fixed-point inputs and row results round to nearest.
Input conversion, reference calculation and printing are outside the timer.

Use an initialized Zephyr workspace with the board's HAL, C++20 support,
and a full C++ standard library. From that workspace set `FP` to the
absolute path of this repository. The application adds microFPlib as an
extra Zephyr module.

```sh
west build -p always -b qemu_cortex_m3 -d build/fp-qemu "$FP/benchmarks/zephyr"
west build -d build/fp-qemu -t run
```

Exit QEMU with Ctrl+A followed by X after the completion message. Use
emulation for numerical checks. Its timing depends on the host.

For a Nucleo F401RE, connect the ST-LINK USB port, then build and flash
from the environment that can see the debug probe. Read the Zephyr console
on the ST-LINK virtual COM port at 115200 8N1 and reset the board.

```sh
west build -p always -b nucleo_f401re -d build/fp-stm32 "$FP/benchmarks/zephyr"
west flash -d build/fp-stm32
```

For the Thingy:53 use the application core with an nRF Connect SDK workspace.
Flashing via SWD requires an external probe. Select the console configured
by the board and check the bootloader layout before flashing.

```sh
west build --no-sysbuild -p always -b thingy53/nrf5340/cpuapp -d build/fp-thingy "$FP/benchmarks/zephyr" -- -DCONFIG_BOARD_ENABLE_CPUNET=n
```

For the matrix workload, divide the reported ticks by 1,000 and by the timer frequency to get
seconds per transform. Timer ticks are CPU cycles only when the timer and
CPU frequencies match. Repeat on an idle board and record the board clock,
compiler, optimization flags and FPU configuration. The unused main-stack
reading covers the entire run including console output. Inspect compiler
`.su` files for individual function frames. These exclude called functions
and interrupts.
