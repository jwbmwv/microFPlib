// SPDX-FileCopyrightText: 2026 James Baldwin
// SPDX-License-Identifier: Apache-2.0

#include <microfplib/microfplib.hpp>
#include <cstdint>
#include <string_view>
#include <type_traits>

static_assert(std::string_view{microfplib::version_info::string()} == MICROFPLIB_TEST_VERSION);
static_assert(microfplib::version().number() == 10000);

using sample = microfplib::fixed<std::int16_t, 3>;
static_assert(sizeof(sample) == sizeof(std::int16_t));
static_assert(alignof(sample) == alignof(std::int16_t));
static_assert(std::is_trivially_copyable_v<sample>);
static_assert((sample::from_raw(500) * sample::from_raw(-200)).raw_value() == -100);

int main() {}
