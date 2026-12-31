# Plan — slang-math

This file lists the work that is open, the limitations a user should know about, the figures that
later changes should not fall below, and the release history. How the library works, how it is
built and the rules for changing it are in [`README.md`](README.md), and
[`AGENTS.md`](AGENTS.md) is the short orientation. Finished work is removed from this file; the
record is the release history below and `git log`.

## Context

slang-math is the header-only C++20 math library at the base of a family of five rendering
repositories (roles and dependency diagram: [The repository family](README.md#the-repository-family)).
The family uses OpenPBR 1.1.2 as its single material model and works towards Theia producing the
unbiased images of Hyperion. slang-math's part is a complete, consistent math package with
Slang/HLSL naming. The plans of the other repositories are `Aether/PLAN.md`, `Harmonia/PLAN.md`,
`Theia/PLAN.md` and `Hyperion/PLAN.md`.

## Open work

No change to the function set is planned. New functions are added when a downstream repository
needs one, together with a test and a minor version bump.

| Topic | State |
|---|---|
| Slang/HLSL function parity | Complete. Every function of the parity plan exists and is tested. The migration of hand-rolled downstream code to these functions is closed in all four sibling repositories; `Harmonia/PLAN.md` and `Theia/PLAN.md` record the result. |
| Test gaps | Open. `rotate`, the scalar `lerp` and `identity<float3x3>()` are never called by a test, and no test uses `uint2` at all: `uint2.hpp` has no covered line. Untested are also the splat constructors, `float3(float2, float)` and `float4(float2, float, float)`, the compound assignment operators, vector-by-vector division, scalar `clamp`, and `determinant(float3x3)` beyond its use inside `determinant(float4x4)`. `rotate` is the only transform builder without a round-trip or identity test. Close the gaps with the next change to `tests/test_slang_math.cpp`; the unit-test figure below rises with it. |
| Transform decomposition | Not planned here. Splitting a matrix into translation, rotation and scale has been possible since `toQuaternion` exists; none of the sibling plans lists it as open work. |
| Version pins | Each downstream repository moves to a newer slang-math tag with its own release. Nothing to do here. |
| Shared clang-tidy driver | Deferred. Each of the five repositories carries its own copy of `check_tidy.py`. A single shared copy, possibly in a separate quality repository, is not decided. |

## Known limitations

- Functions named like a `<cmath>` function exist for vectors only; scalar arguments use `std::`
  ([naming rules](README.md#naming-rules)).
- `isnan`, `isinf` and `isfinite` are not available under these names, not even for vectors. Use
  `any_nan`, `any_inf` and `all_finite`.
- The element types are `float` and `std::uint32_t`. There are no signed integer, `double` or
  boolean vectors, no integer matrices and no non-square matrices.
- The quaternion type is not one of the generic vector types. Only `dot` and `normalize` accept
  it; there is no quaternion `length`, `inverse` or scalar multiplication; a rotation matrix is
  converted back with `toQuaternion(float3x3)` only.
- `inverse` returns the identity matrix for singular input. The caller cannot tell a singular
  matrix from the result.
- Transform and projection builders exist for a right-handed system with the depth range zero to
  one only.
- Only functions that read their elements by name work in constant expressions: the constructors,
  `==`, `m * v`, `cross`, `T::identity()`, and `dot`, `conjugate`, `q * q`, `q * v` and
  `toFloat3x3` for quaternions. The generic operators and the free functions that read through
  `operator[]` are declared `constexpr` too, but a constant expression rejects their `(&x)[i]`
  indexing past the first member. `identity<T>()`, `toFloat4x4`, `normalize(q)` and `slerp` are
  not `constexpr` at all.
- The headers build warning-free with clang-cl, Clang and GCC only. MSVC's own front end, `cl`,
  warns about the `#pragma GCC diagnostic` lines and the nameless structs, so it cannot build
  them with warnings as errors.
- `tools/check_tidy.py` finds clang-tidy through Visual Studio, and `tools/coverage.py` needs
  `llvm-profdata` and `llvm-cov`. On other setups `test_tidy` is skipped (exit code 77) and no
  coverage report is produced.

## Figures to keep

| Measure | Value | What it measures |
|---|---|---|
| Unit tests | 92 | GoogleTest cases in `tests/test_slang_math.cpp`. Each new function adds its test, so the number grows with every new function. |
| Coverage | 94.90 % regions, 94.07 % lines | llvm-cov over the headers under `include/`, measured at v1.0.0 with the 92 tests (clang-cl 22.1.3 on Windows). At v0.4.0 the same lane measured 90.74 % regions and 86.68 % lines with the 62 tests of that time. The CI coverage job has no threshold; it only has to produce a report. |
| Line coverage when the coverage lane was introduced | 90.65 % lines | recorded at v0.3.2. |
| Header size | below 1000 lines per header | the hard limit of the architecture check; the largest header, `functions.hpp`, has about 660 lines. |
| Warnings and lint findings | 0 | warnings fail the build; clang-format, ruff, bandit and actionlint must report nothing. The cppcheck step of CI prints the `objectIndex` warnings and the yamllint step the long lines of the workflow as warnings; both fail only on an error. With the suppressions in `cppcheck.supp`, as the CMake target applies them, cppcheck reports nothing. |

## Release history

The unit-test counts are the number of cases in `tests/test_slang_math.cpp` at each tag. Earlier
plans logged them as ctest totals, which also counted the analysis tests registered on the
developer's machine.

| Version | Date | Content | Unit tests |
|---|---|---|---|
| v1.0.0 | 2026-11-26 | Stable public baseline. The documentation-reference check gets an explicit configuration in `.check-docs-refs.toml`: only paths with a listed prefix or extension count as references. | 92 |
| v0.12.0 | 2026-11-24 | Family version alignment for the shared camera-assembly release. No change to the library. | 92 |
| v0.11.0 | 2026-11-23 | Documentation and roadmap aligned with the family's OpenPBR 1.1.2 baseline. `sign()` converts its result to `float` explicitly. | 92 |
| v0.10.0 | 2026-11-20 | Family version alignment. The downstream migration to the library's functions is complete in all four sibling repositories, and all four use this version. Dead-code check added (`tools/check_dead.py`, ctest entry `test_dead`); a header that a sibling repository includes is not reported as orphan. Documentation aligned with the code. | 92 |
| v0.8.0 | 2026-10-30 | `determinant` for `float4x4`; `v * M` for `float2x2` and `float3x3`; `toFloat3x3(quaternion)`; `toQuaternion(float3x3)` with Shepperd's method. | 92 |
| v0.7.0 | 2026-10-28 | Vector `sin`, `tan`, `asin`, `acos`, `atan`, `atan2`; `faceforward`; `refract` (zero vector on total internal reflection); vector `smoothstep`. | 85 |
| v0.6.0 | 2026-10-28 | Scalar and vector `sign`, `frac`, `rsqrt`, `step`; vector `floor`, `ceil`, `trunc`, `round`, `fmod`, `fma`, `exp2`, `log2`, `log10` and `pow(vector, vector)`; `any_nan`, `any_inf`, `all_finite`. | 78 |
| v0.5.0 | 2026-10-26 | `trs`, `ortho` and `inverseOrtho` (right-handed, depth range zero to one). | 68 |
| v0.4.0 | 2026-10-17 | `saturate` (scalar and all float vector sizes). `translate` loops over the rows instead of unrolling them. Blocking lint and coverage jobs in CI. | 62 |
| v0.3.2 | 2026-10-16 | Coverage lane: the `SLANGMATH_COVERAGE` option and `tools/coverage.py`. The architecture check becomes the check-arch contract gate (`tools/check_arch.py`, ctest entry `test_arch`). | 61 |
| v0.3.1 | 2026-10-15 | Architecture check for include cycles, run at the time by the `check_layers` script in `tools/` with the ctest entry `test_layers`; replaced in v0.3.2. | 61 |
| v0.3.0 | 2026-10-09 | Component names `r`, `g`, `b`, `a` next to `x`, `y`, `z`, `w`; `stpq` is deliberately not provided. Builds without `-Wpedantic` findings. CI on Windows and Linux. `CMakePresets.json` for Windows. The clang-tidy lane (`tools/check_tidy.py`, ctest entry `test_tidy`). The sanitizer option. Strict floating point in the tests. This plan file. | 61 |
| v0.2.1 | 2026-07-29 | Generic vector operators, used by all four downstream repositories. | 60 |
| v0.2.0 | 2026-07-11 | The type set (float and unsigned integer vectors, square matrices, quaternion), row-major layout, transform builders for a right-handed system with zero-to-one depth. | 60 |
| v0.1.x | 2026-07-06 to 2026-07-07 | First releases: Slang/HLSL names (v0.1.3), one canonical interface with the quaternion algebra (v0.1.5). | 26 (v0.1.3), 39 (v0.1.5) |

More detail is in `git log`.
