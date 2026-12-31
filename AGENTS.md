# microFPlib development contract

## Mission

Maintain portable C++20 fixed-point arithmetic for embedded targets, including
MCUs without an FPU. The scalar core owns representation and arithmetic.
microLA owns its optional adapter for these scalars.

## Core constraints

- Keep the scalar core independent of microLA, microUtil, vendor SDKs, and RTOSes.
- Keep core operations free of allocation, exceptions, RTTI, and OS services.
- Prefer `constexpr`, `noexcept`, explicit conversions, and fixed-width integer
  storage when specifying a representation.
- Preserve the documented decimal scale, natural storage alignment, rounding,
  and overflow semantics. Document input bounds and division preconditions.
- Check accumulator bounds before narrowing results. Preserve the output on
  failure for checked operations that promise this behavior.
- Keep CMSIS-DSP and NEON dependencies in their opt-in headers. Verify scale
  and storage compatibility before passing data to a vendor kernel.
- Keep library dependencies one-way. Only the optional microLA adapter
  depends on microFPlib.

## Repository map

- `include/microfplib/` contains scalar arithmetic and optional adapters.
- `tests/` contains scalar smoke and binary fixed-point tests.
- `cmake/` and `zephyr/` provide build integration.
- `README.md`, `doc/`, and `design/` describe usage and design.

## Code style

- Use the shared clang-format-18 configuration and the clang-tidy-18 checks
  for microFPlib headers and tests.
- Use `#pragma once` and a traditional guard in public headers. Name guards
  using `MICROFPLIB_`, the header path below `include/microfplib/`, and the
  extension, all uppercased with separators replaced by underscores.
- Use the `microfplib` namespace and lower snake case for new public functions
  and headers. Preserve existing public names when making unrelated changes.

- Every function Doxygen block must document each named argument with an
  `@param` entry using the name from the declaration. Describe what the
  caller passes and any applicable units, valid ranges, or lifetime
  requirements. Use `@param[in]`, `@param[out]`, or `@param[in,out]` where
  direction matters. Document template parameters separately with `@tparam`.

## Verification

- Run the host build and tests with warnings treated as errors.
- Cover scale, negative values, rounding boundaries, saturation, and output
  preservation on accumulator overflow when changing arithmetic.
- Cross-compile embedded changes for Cortex-M0+ and Cortex-M3 when the toolchain
  is available. Report compile-only results separately from hardware runs.
- Check both build-tree and installed CMake consumers when changing exports.
  Validate Zephyr and optional vendor adapters with their actual dependencies
  when those integrations change.

## Licensing

- License all first-party code exclusively under Apache-2.0. Start source,
  build and script files with the SPDX file copyright and license lines
  used in this repository, after a shebang where present.
- Use the actual copyright holder and year. Keep existing attributions.
  Do not repeat copyright, author or licensing text in Doxygen blocks.
- Keep the official Apache text in `LICENSE` and `LICENSES/Apache-2.0.txt`
  unchanged. Keep attribution in `NOTICE` and AI disclosures in
  `AI_DISCLOSURE.md`.
- Preserve third-party terms. Record bundled exceptions in `REUSE.toml`,
  `LICENSES/`, the notice and the licensing check. Use REUSE annotations
  for formats without suitable comments. Never relabel vendor code.
- Run `python3 scripts/check_licenses.py` with the REUSE tool installed.
  Update package metadata and include `LICENSE` and `NOTICE` in distributions.
