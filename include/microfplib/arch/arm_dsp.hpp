// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#pragma once
#ifndef MICROFPLIB_ARCH_ARM_DSP_HPP
#define MICROFPLIB_ARCH_ARM_DSP_HPP
#include <cstdint>
#if defined(__ARM_FEATURE_DSP) && defined(__arm__) && (defined(__GNUC__) || defined(__clang__)) && \
    !defined(MICROFPLIB_PORTABLE)
#include <arm_acle.h>
#define MICROFPLIB_ARM_DSP 1
#else
#define MICROFPLIB_ARM_DSP 0
#endif
#endif
