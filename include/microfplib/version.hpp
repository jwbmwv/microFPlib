// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

/// @file version.hpp
/// @brief Compile-time release version.
#pragma once

namespace microfplib
{
struct version_info
{
    unsigned major;
    unsigned minor;
    unsigned patch;

    [[nodiscard]] constexpr unsigned           number() const noexcept { return major * 10000U + minor * 100U + patch; }
    [[nodiscard]] static constexpr const char* string() noexcept { return "1.0.0"; }
};

[[nodiscard]] constexpr version_info version() noexcept
{
    return {1, 0, 0};
}
}  // namespace microfplib
