// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file geometry.hpp
/// @brief Fixed-point angular functions using the shared CORDIC implementation.
#pragma once
#ifndef MICROFPLIB_GEOMETRY_HPP
#define MICROFPLIB_GEOMETRY_HPP
#include "fixed_ops.hpp"
namespace microfplib::geometry
{
using microfplib::atan2;
using microfplib::degrees;
using microfplib::radians;
using microfplib::sincos;
using microfplib::wrap_angle;
}  // namespace microfplib::geometry
#endif
