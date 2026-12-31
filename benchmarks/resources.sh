#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 James Baldwin
# SPDX-License-Identifier: Apache-2.0

# Run from the repository root. An object estimate excludes linked helpers.
set -euo pipefail
mkdir -p build/resources
for cpu in cortex-m0plus cortex-m3 cortex-m4 cortex-m33; do
    for probe in embedded resource_probe; do
        output="build/resources/$cpu-$probe"
        arm-none-eabi-g++ -std=c++20 -Os -mcpu="$cpu" -mthumb -Iinclude \
            -fstack-usage -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti \
            -Wall -Wextra -Werror -c "tests/$probe.cpp" -o "$output.o"
        arm-none-eabi-size "$output.o" | tee "$output.size"
        arm-none-eabi-nm -u "$output.o" >"$output.helpers"
        if grep -E '__aeabi_([fd]|[iu]?(l|i)2[fd])|__(add|sub|mul|div)(sf|df)3' "$output.helpers"; then
            echo "Unexpected floating-point dependency in $output" >&2
            exit 1
        fi
    done
done
