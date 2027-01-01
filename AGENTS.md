# AGENTS.md — slang-math

Short orientation for coding agents working in this repository. The reference for people is
the [README](README.md); this file points the way and lists the facts that are easy to get wrong.
Open work, known limitations and the release history are in [PLAN.md](PLAN.md).

## What this repository is

slang-math is the header-only C++20 math library at the base of the rendering family: vector,
matrix and quaternion types and free functions for host-side C++, named and laid out like the
Slang/HLSL types, with no dependency outside the standard library. The dependency direction is
slang-math → Aether → Harmonia → Theia and Hyperion. Aether and Harmonia fetch it with CMake
`FetchContent` at a release tag; to build them against a local checkout, configure them with
`-DFETCHCONTENT_SOURCE_DIR_SLANG_MATH=<path to the checkout>`.

## Where to read

| Topic | Read |
|---|---|
| The five repositories and how they depend on each other | [README: The repository family](README.md#the-repository-family) |
| The architecture of the whole engine (system, software; static and dynamic views) | [Harmonia's ARCHITECTURE.md](https://github.com/McNopper/Harmonia/blob/main/ARCHITECTURE.md) |
| Including the library, the CMake target, what each header holds | [README: Using the library](README.md#using-the-library) |
| Types, sizes, constructors; row-major layout and the upload rule | [README: Types](README.md#types), [README: Matrix layout](README.md#matrix-layout) |
| Which names exist and which functions have scalar forms | [README: Naming rules](README.md#naming-rules) |
| Every function with its arguments and its behavior in special cases | [README: Functions](README.md#functions) |
| Presets, build options, what the test suite covers | [README: Build and test](README.md#build-and-test) |
| Lint, static analysis, coverage, documentation references, what CI runs | [README: Quality checks](README.md#quality-checks) |
| Commits, version bumps, the family release order | [README: Conventions](README.md#conventions) |
| The library's place in the family, its contract and the include rules of the headers | [ARCHITECTURE.md](ARCHITECTURE.md) |
| Every tool: purpose, call, output, exit codes | [tools/README.md](tools/README.md) |

## Gotchas

- Matrices are stored row-major, like the Slang matrices in the family's shaders, which are
  compiled with `-matrix-layout-row-major`. `m[row][col]` means the same as in Slang,
  `value_ptr(m)` is uploaded without a transpose, `M * v` is Slang `mul(M, v)` and `v * M` is
  `mul(v, M)`.
- One canonical name per operation, no aliases: `lerp` (not `mix`), `frac` (not `fract`),
  `toFloat3x3` (not `mat3`). Only a right-handed system with zero-to-one depth exists, so
  `lookAt` and `perspective` carry no `RH` or `ZO` suffix.
- Functions named like a `<cmath>` function exist for vectors only; scalar callers use `std::`.
  `isnan`, `isinf` and `isfinite` are never defined in namespace `sm`, not even for vectors; the
  classification functions are `any_nan`, `any_inf` and `all_finite`.
- The library is a complete set: every supported scalar has vectors in sizes 2, 3 and 4, and a
  new scalar is added as a full set. Free functions are generic over the concepts `vec`,
  `float_vec` and `square_mat`; `determinant` and `inverse` stay specialized per size.
- Sizes, indices and signatures use `std::int32_t` and `std::uint32_t`, never bare `int` or
  `unsigned`.
- A new function is added together with a round-trip or identity test and is a minor version
  bump. A new header is added to the umbrella header `slang-math.hpp`.

## Build and test

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
cmake --build build
ctest --test-dir build --output-on-failure
```

The same with the presets (Ninja, Release, clang-cl, Windows only): `cmake --preset win`,
`cmake --build --preset win`, `ctest --preset win`. `ctest -LE analysis` runs only the unit tests of
`tests/test_slang_math.cpp`; their number is in [Build and test](README.md#build-and-test).

## Checks

| Check | Command |
|---|---|
| Formatting, as CI checks it | `cmake --build build --target format-check` (clang-format 22.1.3) |
| clang-tidy, classified | `python tools/check_tidy.py` |
| Architecture contract | `python tools/check_arch.py` |
| Seam contract | `python tools/check_seams.py` (the rules in `tools/check_seams.toml`) |
| Dead code | `python tools/check_dead.py --family ..` |
| Documentation references | `python tools/check_docs_refs.py . --strict` |
| Build and all registered tests | `cmake --build build --target verify` |
| Everything a release needs | `cmake --build build --target verify-full` |

CI (`.github/workflows/build.yml`) has three jobs that all have to pass: lint (clang-format
22.1.3, cppcheck, ruff, bandit, the architecture, seam and documentation gates, the Mermaid check,
actionlint, yamllint), build and test on `windows-latest` with clang-cl and `ubuntu-26.04` with
g++, and the coverage report. `test_tidy`, `test_arch`, `test_docs_refs`, `test_seams`, `test_check_seams`, `test_check_dead`, `test_mermaid` and `test_dead` carry
the label `analysis`;
`test_arch`, `test_docs_refs`, `test_seams`, `test_check_seams` and `test_check_dead` are always registered (their engines are vendored in
`tools/`), `test_mermaid` where Node and the Mermaid install exist (`npm ci` in
`tools/mermaid`), `test_dead` where the sibling checkouts exist next to the repository, and an entry
ends with exit code 77, reported as skipped, when a tool it needs is missing. Coverage
(`-DSLANGMATH_COVERAGE=ON`, then `python tools/coverage.py`) and the sanitizer option
(`-DSLANGMATH_SANITIZER=address`, `undefined` or `thread`) need Clang or GCC.

## Conventions

- Commit per repository; push only when asked.
- An API addition is a minor version bump. A breaking rename migrates all call sites in Aether,
  Harmonia, Theia and Hyperion in the same change.
- A defect is fixed at once, in the code that owns it. A compiler warning is a build failure and
  is fixed, never silenced.
- slang-math is tagged first in the family release order (slang-math → Aether → Harmonia →
  Theia and Hyperion). Tags are pushed; downstream repositories raise their `GIT_TAG` pins in
  their own release commits.
- Markdown follows the code: a relative link or a backticked file path in a Markdown file points
  to an existing file.
