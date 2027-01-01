# slang-math

[![Build](https://github.com/McNopper/slang-math/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/McNopper/slang-math/actions/workflows/build.yml)

slang-math is a standalone, header-only C++20 math library. Its types and functions follow the
Slang/HLSL vocabulary (`float2`, `float3`, `float4`, `float2x2`, `float3x3`, `float4x4`, `uint2`,
`uint3`, `uint4`, `quaternion`), and matrices are stored row-major, the layout the family compiles
its Slang shaders for. Host-side C++ and shader code therefore share one vocabulary and one matrix
convention: a matrix is uploaded to the GPU without a transpose and multiplied on the left.

The library has no source files and depends only on the C++ standard library. Everything lives in
the headers under `include/slang-math/`, in namespace `sm`. It is the base dependency of a family
of five rendering repositories.

- [The repository family](#the-repository-family)
- [Using the library](#using-the-library)
- [Types](#types)
- [Matrix layout](#matrix-layout)
- [Naming rules](#naming-rules)
- [Functions](#functions)
- [Repository layout](#repository-layout)
- [Build and test](#build-and-test)
- [Quality checks](#quality-checks)
- [Conventions](#conventions)
- [Where to read more](#where-to-read-more)

## The repository family

slang-math is the root of the family, five repositories that form the engine: slang-math (this
repository, the header-only math library), Aether (the file-format library), Harmonia (the
shared Vulkan library), Theia (the real-time renderer) and Hyperion (the offline path tracer and
the reference renderer). Every dependency points one way, slang-math → Aether → Harmonia →
Theia and Hyperion, so the library includes nothing of the family and nothing outside the
standard library. Aether and Harmonia fetch slang-math with CMake FetchContent and pin a release
tag; Theia and Hyperion receive it through them. The architecture of the whole engine, top-down
with static and dynamic views, is described once in
[Harmonia's ARCHITECTURE.md](https://github.com/McNopper/Harmonia/blob/main/ARCHITECTURE.md);
how the library is consumed and what it fixes is in [ARCHITECTURE.md](ARCHITECTURE.md), and the
function reference in this README. The scene and material file formats belong to
[Aether](https://github.com/McNopper/Aether/blob/main/README.md).

## Using the library

```cpp
#include <slang-math/slang-math.hpp>   // everything, or single headers:

#include <slang-math/float3.hpp>       // a vector type
#include <slang-math/functions.hpp>    // free functions for vectors and matrices
#include <slang-math/transform.hpp>    // affine builders and camera projections
```

A short example:

```cpp
const sm::float4x4 view  = sm::lookAt({0.f, 0.f, 5.f}, {0.f, 0.f, 0.f}, {0.f, 1.f, 0.f});
const sm::float4x4 proj = sm::perspective(sm::radians(60.f), 16.f / 9.f, 0.1f, 100.f);
const sm::float4x4 world =
    sm::trs({1.f, 2.f, 3.f}, sm::angleAxis(sm::radians(30.f), {0.f, 1.f, 0.f}), {1.f, 1.f, 1.f});

const sm::float4 clip = proj * view * world * sm::float4{0.f, 0.f, 0.f, 1.f}; // Slang: mul(M, v)
const float* rows = sm::value_ptr(view); // upload as it is: no transpose
```

| Header | Contents |
|---|---|
| `operators.hpp` | The concepts `vec` and `float_vec` and the arithmetic operators shared by all vectors. |
| `float2.hpp`, `float3.hpp`, `float4.hpp` | Float vectors. |
| `uint2.hpp`, `uint3.hpp`, `uint4.hpp` | Unsigned integer vectors. |
| `float2x2.hpp`, `float3x3.hpp`, `float4x4.hpp` | Row-major matrices, including `m * v` and `v * m`. |
| `quaternion.hpp` | `quaternion`, its algebra and the conversions to and from rotation matrices. |
| `functions.hpp` | The free functions in the tables below, including `transpose`, `inverse`, `determinant` and the matrix product. |
| `transform.hpp` | Affine builders, camera projections, `angleAxis` and `identity<T>()`. |
| `slang-math.hpp` | Umbrella header that includes all of the above. |

Besides construction, indexing, `==` and `identity()`, the matrix headers declare only the
products `m * v` and `v * m`. The matrix product, `transpose`, `inverse` and `determinant` need
`functions.hpp`. The include structure of the headers is shown in
[`ARCHITECTURE.md`](ARCHITECTURE.md).

In CMake:

```cmake
include(FetchContent)
FetchContent_Declare(
    slang_math
    GIT_REPOSITORY https://github.com/McNopper/slang-math.git
    GIT_TAG v1.0.0-pre-alpha             # a release tag
)
FetchContent_MakeAvailable(slang_math)

target_link_libraries(my_target PRIVATE slang-math::slang-math)
```

- `slang-math::slang-math` is an interface library: it adds the include directory and requires
  C++20. Nothing is compiled and nothing has to be configured.
- To build against a local checkout instead of the published tag, configure the consuming project
  with `-DFETCHCONTENT_SOURCE_DIR_SLANG_MATH=<path to the slang-math checkout>`.
- The tests are built only when slang-math is the top-level project. When another project fetches
  it, or adds a checkout that is already on disk with `add_subdirectory(slang-math)`, only the
  interface target is defined.

## Types

All types are tightly packed and default-constructible: vectors and matrices to zero,
`quaternion` to the identity. Constructors, `==`, `m * v`, `cross`, the scalar `clamp`,
`saturate` and `lerp`, `T::identity()` and the `constexpr` quaternion functions (`dot`,
`conjugate`, `q * q`, `q * v`, `toFloat3x3`) work in constant expressions. The generic free
functions of `functions.hpp` are only partly `constexpr` (counted on 2026-12-31): of the 51
definitions templated over `vec`, `float_vec` or `square_mat`, 11 are — `dot`, `min`, `max`, the
two vector `clamp` overloads, `saturate`, the two vector `lerp` overloads, `reflect`,
`transpose` and the matrix product — and the other 40 are plain `inline`; the size-specialized
`determinant` overloads and `toFloat2x2`/`toFloat3x3(float4x4)` are `constexpr` as well (the list
is the contract row in
[ARCHITECTURE.md](ARCHITECTURE.md#the-library-contract)). The generic vector operators and every
one of these functions read their elements through `operator[]`, so although they are declared
`constexpr` they do not work in a constant expression: they index past the first member with
`(&x)[i]`, which a constant expression is not allowed to do (the indexing is described under
[Conventions](#conventions)).
The sizes and member offsets of the table are asserted in the umbrella header
`include/slang-math/slang-math.hpp` (`static_assert` for every type, row-major offsets for the
matrices): the renderers embed `sm::uint3` and `sm::uint4` in GPU structs, so a layout that changed
would fail every consumer's compile instead of silently changing those structs.

| Type | Components | Size | Notes |
|---|---|---|---|
| `sm::float2` | `x`, `y` | 8 bytes | `r`, `g` are other names for `x`, `y` |
| `sm::float3` | `x`, `y`, `z` | 12 bytes | `r`, `g`, `b` are other names for `x`, `y`, `z` |
| `sm::float4` | `x`, `y`, `z`, `w` | 16 bytes | `r`, `g`, `b`, `a` are other names for the components; `static_cast<float3>(v)` drops `w` |
| `sm::uint2` | `x`, `y` | 8 bytes | Elements are `std::uint32_t` |
| `sm::uint3` | `x`, `y`, `z` | 12 bytes | |
| `sm::uint4` | `x`, `y`, `z`, `w` | 16 bytes | |
| `sm::float2x2` | 2 rows of `float2` | 16 bytes | Row-major |
| `sm::float3x3` | 3 rows of `float3` | 36 bytes | Row-major |
| `sm::float4x4` | 4 rows of `float4` | 64 bytes | Row-major |
| `sm::quaternion` | `x`, `y`, `z`, `w` | 16 bytes | `w` is the scalar part |

- Indexing: `v[i]` on vectors. `m[row]` returns a row, so `m[row][col]` is one element.
- Constructors: from the components; from a shorter vector and scalars (`float3(float2, float)`,
  `float4(float3, float)`, `float4(float2, float, float)`); as an explicit splat (`float3(1.f)`).
  Matrices are built from their rows or as an explicit diagonal (`float4x4(1.f)` is the identity).
  Matrices and `quaternion` also provide `T::identity()`.
- Component names: only `xyzw` and `rgba`, the two sets Slang offers. GLSL's `stpq` is
  deliberately absent. The second set of names is an anonymous struct inside a union, a language
  extension that clang-cl, Clang and GCC accept; a scoped `#pragma GCC diagnostic ignored
  "-Wpedantic"` around the union silences the pedantic diagnostic. `tests/CMakeLists.txt`
  additionally passes `-Wno-language-extension-token` to Clang (compiler ID `Clang` or
  `AppleClang`); with Clang 22.1.3 the headers and the test translation unit also compile
  without it under `/W4 /WX /permissive-` and under `-Wall -Wextra -Werror -Wpedantic`
  (2026-12-31), so the flag guards other Clang versions and is not a requirement of the
  headers. MSVC's own compiler front end, `cl`, is not supported: it warns about the
  unknown `GCC` pragma and about the nameless struct, so it cannot build the headers with
  warnings as errors.
- Equality: `==` compares all components.

## Matrix layout

Matrices are stored **row-major**: each row is contiguous in memory.

```
float4x4 m{ {1,0,0,tx},   // row 0
             {0,1,0,ty},   // row 1
             {0,0,1,tz},   // row 2
             {0,0,0, 1} }; // row 3
```

`m[row][col]` is the element in row `row` and column `col`, the same meaning as in Slang/HLSL.

The CPU and GPU byte layouts are identical when the shader reads its matrices row-major: Slang
compiled with `-matrix-layout-row-major`, which is how the family compiles every shader, or an
HLSL matrix declared `row_major` or under `#pragma pack_matrix(row_major)`. Then `value_ptr(m)`
or `&m` is uploaded as it is, and the shader multiplies on the left, `mul(M, v)`. The defaults go
the other way (`slangc` and HLSL pack matrices column-major into constant buffers by default), so
without one of these settings a matrix in a constant buffer arrives transposed, and the shader
has to multiply on the right, `mul(v, M)`, to get the same result.

| C++ | Slang/HLSL |
|---|---|
| `M * v` | `mul(M, v)`: column-vector transform |
| `v * M` | `mul(v, M)`: row-vector form |
| `v * M == transpose(M) * v` | holds for every matrix |

## Naming rules

1. One canonical name per operation, no aliases. The GLSL/glm spellings (`mix`, `fract`,
   `inversesqrt`, `mat3`, `mat4_cast`, `toMatrix`, `lookAtRH`, `perspectiveRH_ZO`, …) do not
   exist.
2. Where Slang/HLSL has an intrinsic, its spelling is used: `dot`, `cross`, `normalize`, `length`,
   `lerp`, `clamp`, `reflect`, `transpose`, `inverse`, `radians`, `degrees`.
3. Conversions follow the `toFloatNxN` pattern: `toFloat3x3(float4x4)` (upper-left block) and
   `toFloat4x4(quaternion)` (rotation matrix). Slang has no quaternion type, so the quaternion
   algebra uses the common mathematical names.
4. The library has one coordinate convention (right-handed, depth range zero to one), so `lookAt`,
   `perspective`, `inverseLookAt` and `inversePerspective` carry no `RH` or `ZO` suffix.
5. The quaternion is stored as `(x, y, z, w)` with the identity `{0, 0, 0, 1}`, like a Slang
   `float4` and unlike glm's `(w, x, y, z)`.

Which forms a function has follows from its name:

| Group | Names | Forms |
|---|---|---|
| Free of name collisions | `saturate`, `sign`, `frac`, `rsqrt`, `step`, `clamp`, `lerp`, `smoothstep` | scalar and vector |
| Angle conversion and constants | `radians`, `degrees`, `pi<float>()` | scalar only |
| Same name as a `<cmath>` function | `abs`, `sqrt`, `exp`, `exp2`, `log`, `log2`, `log10`, `pow`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `floor`, `ceil`, `trunc`, `round`, `fmod`, `fma` | vector only; scalar arguments use `std::` |
| Classification | `any_nan`, `any_inf`, `all_finite` | vector only |
| Geometry | `cross`, `length`, `normalize`, `distance`, `reflect`, `refract`, `faceforward` | vector only |
| Also for integer vectors | `dot`, `min`, `max`, `clamp`, `value_ptr` | vector |

`<cmath>` also declares its functions in the global namespace, so with `using namespace sm;` a
scalar `sm::sqrt(float)` next to `std::sqrt` would make an unqualified `sqrt(x)` ambiguous. The
same applies to `isnan`, `isinf` and `isfinite`: on Windows the C runtime declares them as
unconstrained templates that accept any type, so they are never defined in namespace `sm`, not
even for vectors.

## Functions

In the tables, *float vectors* are `float2`, `float3` and `float4`. *Any vector* also includes
`uint2`, `uint3` and `uint4`. All types and functions are in namespace `sm`.

### Behavior in special cases

| Case | Behavior |
|---|---|
| `normalize(v)` with a zero-length vector | returns the zero vector |
| `normalize(q)` with a zero quaternion | returns the identity quaternion |
| `inverse(m)` with a singular matrix | returns the identity matrix. The absolute value of the determinant (2×2, 3×3) or of a pivot (4×4) below `kSingularEpsilon` counts as singular |
| `sign(x)` | `-1` below zero, `1` above, `0` for zero and for NaN |
| `frac(x)` | `x - floor(x)`, so in `[0, 1)` for finite `x` |
| `fmod(x, y)` | truncated remainder; its sign follows `x` |
| `round(x)` | nearest integer; halfway cases away from zero |
| `step(edge, x)` | `0` when `x < edge`, otherwise `1` |
| `refract` beyond the critical angle | returns the zero vector (total internal reflection) |
| `slerp(a, b, t)` | takes the shorter arc (`b` is negated when `dot(a, b)` is negative) and uses normalized linear interpolation when `dot(a, b)` exceeds `kSlerpParallelThreshold` |
| `toQuaternion(m)` | `m` must be an orthonormal rotation matrix; other input gives undefined results |
| `lookAt`, `inverseLookAt` | need `center != eye` and an `up` that is not parallel to the view direction |
| `rotate`, `angleAxis` | need a non-zero axis |

The functions in the last two rows do not test their arguments: a zero-length input to
`normalize` stays zero, so a degenerate argument gives a degenerate matrix or quaternion.

### Vector functions

| Function | Applies to | Result |
|---|---|---|
| `+`, `-`, `*` | any vector, component-wise; a scalar is allowed on either side | vector |
| `/` | float vectors only, also with a scalar | component-wise quotient |
| `-v` | any vector | negated vector |
| `+=`, `-=`, `*=`, `/=` | any vector with a vector or a scalar (`/=` float vectors only) | in place |
| `dot(a, b)` | any vector | sum of the component products, in the element type |
| `cross(a, b)` | `float3` | cross product |
| `length(v)` | float vectors | Euclidean length |
| `distance(a, b)` | float vectors | `length(b - a)` |
| `normalize(v)` | float vectors | `v` scaled to length 1 |
| `min(a, b)`, `max(a, b)` | any vector | component-wise minimum and maximum |
| `clamp(v, lo, hi)` | any vector | component-wise; `lo` and `hi` are scalars or vectors |
| `saturate(v)` | scalar, float vectors | `clamp(v, 0, 1)` |
| `lerp(a, b, t)` | scalar; float vectors with a scalar or a vector `t` | `a + t * (b - a)` |
| `sign(x)` | scalar, float vectors | `-1`, `0` or `1` |
| `frac(x)` | scalar, float vectors | fractional part |
| `rsqrt(x)` | scalar, float vectors | `1 / sqrt(x)` |
| `step(edge, x)` | scalar; float vectors | step function |
| `smoothstep(e0, e1, x)` | scalar; float vectors (then all three arguments are vectors) | Hermite curve from `0` at `e0` to `1` at `e1`, clamped outside the interval |
| `abs(v)`, `sqrt(v)` | float vectors | component-wise |
| `exp(v)`, `exp2(v)`, `log(v)`, `log2(v)`, `log10(v)` | float vectors | component-wise |
| `pow(v, p)` | float vectors; `p` is a scalar or a vector | component-wise |
| `sin(v)`, `cos(v)`, `tan(v)`, `asin(v)`, `acos(v)`, `atan(v)` | float vectors | component-wise, angles in radians |
| `atan2(y, x)` | float vectors | angle of `y / x`, quadrant from the signs of both |
| `floor(v)`, `ceil(v)`, `trunc(v)`, `round(v)` | float vectors | component-wise |
| `fmod(x, y)` | float vectors | component-wise remainder |
| `fma(a, b, c)` | float vectors | `a * b + c` |
| `reflect(i, n)` | float vectors | `i - 2 * dot(i, n) * n` |
| `refract(i, n, eta)` | float vectors; `eta` is a scalar | refracted direction; `eta` is the ratio of the two refractive indices |
| `faceforward(n, i, nref)` | float vectors | `n` when `dot(nref, i) < 0`, otherwise `-n` |
| `any_nan(v)` | float vectors | `true` when any component is NaN |
| `any_inf(v)` | float vectors | `true` when any component is infinite |
| `all_finite(v)` | float vectors | `true` when every component is finite |
| `radians(deg)`, `degrees(rad)` | scalar | angle conversion |
| `pi<float>()` | | π |
| `value_ptr(v)` | any vector | pointer to the first element (`const` and mutable) |

### Matrix functions

| Function | Result |
|---|---|
| `m1 * m2` | matrix product |
| `m * v` | column-vector transform: row `i` of the result is `dot(row i of m, v)` (Slang `mul(M, v)`) |
| `v * m` | row-vector form (Slang `mul(v, M)`), equal to `transpose(m) * v` |
| `transpose(m)` | transpose |
| `determinant(m)` | closed form for 2×2 and 3×3; cofactor expansion along the first row for 4×4 |
| `inverse(m)` | closed form for 2×2, Cramer's rule for 3×3, Gauss-Jordan elimination with partial pivoting for 4×4 |
| `inverseTranspose(m)` | `transpose(inverse(m))`, the normal matrix |
| `toFloat2x2(m)` | upper-left 2×2 block of a `float3x3` or `float4x4` |
| `toFloat3x3(m)` | upper-left 3×3 block of a `float4x4` |
| `identity<T>()` | identity for every matrix type and for `quaternion` |
| `value_ptr(m)` | `const float*` (or `float*`) to the first element |

### Transforms and projections

All builders use a right-handed coordinate system with the depth range zero to one (Vulkan), and
`M * v` applies the transform.

| Function | Result |
|---|---|
| `translate(m, v)` | `m * T(v)` |
| `scale(m, v)` | `m * S(v)`, non-uniform scaling |
| `rotate(m, angle, axis)` | `m * R`: rotation by `angle` radians about `axis` (Rodrigues' formula; the axis is normalized) |
| `trs(t, q, s)` | `T(t) * R(q) * S(s)` in one pass: scale, then rotate, then translate. Same as `translate(scale(toFloat4x4(q), s), t)` |
| `lookAt(eye, center, up)` | view matrix; rows 0 to 2 hold the camera basis (right, up, minus forward) |
| `inverseLookAt(eye, center, up)` | analytical inverse of `lookAt`: rebuilds the basis instead of running an elimination (the code comments estimate about 128 times cheaper than `inverse`) |
| `perspective(fovY, aspect, zNear, zFar)` | perspective projection; `fovY` in radians, `aspect` is width over height, `zNear > 0` and `zFar > zNear` |
| `inversePerspective(fovY, aspect, zNear, zFar)` | analytical inverse of `perspective` |
| `ortho(left, right, bottom, top, zNear, zFar)` | orthographic projection; the camera looks down the negative Z axis |
| `inverseOrtho(left, right, bottom, top, zNear, zFar)` | analytical inverse of `ortho` |
| `angleAxis(angle, axis)` | rotation quaternion, `angle` in radians |

### Quaternion algebra

| Function | Result |
|---|---|
| `dot(a, b)` | four-component dot product |
| `normalize(q)` | unit quaternion; the identity for a zero quaternion |
| `conjugate(q)` | negates `x`, `y` and `z`; for a unit quaternion this is the inverse rotation |
| `a * b` | Hamilton product. `(a * b) * v` equals `a * (b * v)`: `b` is applied first |
| `q * v` | rotates the `float3` `v` by the unit quaternion `q` |
| `slerp(a, b, t)` | spherical linear interpolation between unit quaternions |
| `toFloat4x4(q)`, `toFloat3x3(q)` | rotation matrix of `q` |
| `toQuaternion(m)` | quaternion of an orthonormal `float3x3` rotation matrix (Shepperd's method) |

`quaternion` is not one of the generic vector types: the vector functions in
[Vector functions](#vector-functions) do not accept it, apart from the `dot` and `normalize`
overloads above. There is no `toQuaternion` overload for `float4x4`; use `toQuaternion(toFloat3x3(m))`.

### Constants

| Name | Value | Defined in | Used by |
|---|---|---|---|
| `pi<float>()` | π | `functions.hpp` | `radians`, `degrees` |
| `kSingularEpsilon` | `1e-10` | `functions.hpp` | the singular-matrix test of `inverse` |
| `kSlerpParallelThreshold` | `0.9995` | `quaternion.hpp` | the fallback of `slerp` to normalized linear interpolation |

## Repository layout

| Path | Content |
|---|---|
| `include/slang-math/` | The library: the headers listed in [Using the library](#using-the-library). |
| `tests/` | The GoogleTest suite in `tests/test_slang_math.cpp`, its CMake file and `tests/.clang-tidy`, the clang-tidy profile of the test code (the root profile without the checks that misjudge the GoogleTest macros). |
| `tools/` | `check_arch.py`, `check_dead.py`, `check_docs_refs.py`, `check_tidy.py`, `coverage.py`, `check_dead.exceptions`, the Mermaid gate in `tools/mermaid/`, and their description in `tools/README.md`; see [`tools/README.md`](tools/README.md). |
| `cmake/cppcheck.cmake` | The CMake targets `cppcheck`, `cppcheck-strict` and `cppcheck-xml`. |
| `.github/workflows/build.yml` | Continuous integration. |
| `.github/FUNDING.yml` | The GitHub Sponsors profile of the repository. |
| `CMakePresets.json` | The `win` presets for configure, build and test. |
| `CMakeLists.txt` | The interface target, the optional targets and the ctest entries. |
| `LICENSE` | The MIT license of the library. |
| `ARCHITECTURE.md` | The detailed design and the module contract: the include contract of the headers. |
| `AGENTS.md` | The orientation for coding agents. |
| `PLAN.md` | Open work, known limitations and release history. |
| `.check-docs-refs.toml` | The settings of the documentation-reference check. |
| `.clang-format`, `.clang-tidy`, `.github/actionlint.yaml`, `ruff.toml`, `cppcheck.supp` | Tool configuration. |

## Build and test

Requirements: a C++20 compiler and CMake 3.25 or newer. The commands below use the Ninja
generator. GoogleTest, pinned to v1.15.2, is the only third-party dependency. CMake downloads it
with FetchContent when the tests are built, so the first configure needs network access.

Windows, clang-cl:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl
cmake --build build
ctest --test-dir build --output-on-failure
```

The presets in `CMakePresets.json` (Windows only) run the same three steps:

```powershell
cmake --preset win
cmake --build --preset win
ctest --preset win
```

`win-shared` is `win` with a Ninja job pool of at most 8 compile jobs and 2 link jobs, for a
machine other people or agents build on (`cmake --preset win-shared`, `cmake --build --preset
win-shared`).

Linux, g++ (the configuration CI uses):

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build
ctest --test-dir build --output-on-failure
```

The test target compiles every header with warnings as errors and with strict, deterministic
floating point: clang-cl `/W4 /WX /permissive- /fp:strict /Zc:__cplusplus`; Clang and GCC
`-Wall -Wextra -Werror -Wpedantic -ffp-contract=off -fno-fast-math`.

A `ctest` run contains:

- 92 GoogleTest cases from `tests/test_slang_math.cpp`, one ctest entry each: vector arithmetic
  and the component aliases, the matrix and quaternion round trips, every function family, the
  projection and view round trips, and the concepts as compile-time assertions.
- Up to seven analysis entries with the label `analysis`: `test_tidy`, `test_arch`,
  `test_docs_refs`, `test_seams`, `test_check_seams` and `test_check_dead` in every checkout (their engines are
  vendored in `tools/`), `test_mermaid` where
  Node and the Mermaid install exist (`npm ci` in `tools/mermaid`), and `test_dead`
  where the sibling repositories exist next to this one (see [Quality checks](#quality-checks)).
  `ctest -LE analysis` runs only the unit tests. An analysis entry ends with exit code 77, which
  ctest reports as skipped, when a tool it needs is missing.

The analysis and formatting targets are switched by five options, defined only when slang-math
is the top-level project:

| CMake option | Default | Effect |
|---|---|---|
| `ENABLE_CLANG_TIDY` | `ON` | Defines the `tidy` target when `clang-tidy` is found. Needs Ninja or Makefiles with Clang or GCC. |
| `ENABLE_CLANG_TIDY_IN_BUILD` | `OFF` | Runs clang-tidy alongside the compiler on every translation unit instead of as a separate target. |
| `ENABLE_CLANG_FORMAT` | `ON` | Defines the `format` target, which applies clang-format, and `format-check`, which fails on a difference, when `clang-format` is found. |
| `ENABLE_CPPCHECK` | `ON` | Includes `cmake/cppcheck.cmake`, which defines the `cppcheck`, `cppcheck-strict` and `cppcheck-xml` targets. Needs Ninja or Makefiles with Clang or GCC. |
| `ENABLE_CPPCHECK_IN_BUILD` | `OFF` | Runs cppcheck alongside the compiler on every translation unit. |

The aggregate targets `verify` (build and test) and `verify-full` (verify, plus `format-check`,
`tidy` and `cppcheck`, each only when its target exists) are defined next to them.

Optional build configurations:

| CMake option | Value | Effect |
|---|---|---|
| `SLANGMATH_SANITIZER` | `address`, `undefined` or `thread` | Builds the tests with that sanitizer. Needs GNU-style clang or GCC; a configure with `cl` or clang-cl stops with an error (use WSL on Windows). |
| `SLANGMATH_COVERAGE` | `ON` | Instruments the build for coverage; run `python tools/coverage.py` for the report. Needs Clang or GCC to configure, and the LLVM tools `llvm-profdata` and `llvm-cov` for the report. |

## Quality checks

Continuous integration is `.github/workflows/build.yml`. It runs on every push, on pull requests
and on manual dispatch, with three jobs that all have to pass:

| Job | Runs on | Steps |
|---|---|---|
| `lint` | `ubuntu-latest` | clang-format 22.1.3 in check mode over `include/` and `tests/`; cppcheck (`warning`, `portability`) over `include/`, where one line of severity `error` fails the job; the known `objectIndex` warnings are printed and do not fail it; `ruff check tools/` with the rules in `ruff.toml`; `bandit -r tools/` with a fixed skip list; the architecture gate (`python tools/check_arch.py --repo . --doc ARCHITECTURE.md`), the seam gate (`python tools/check_seams.py --repo .`) and the documentation gate (`python tools/check_docs_refs.py . --strict`), the same commands as `test_arch`, `test_seams` and `test_docs_refs`; the Mermaid gate (`npm ci`, then `node check_mermaid.mjs ../..` in `tools/mermaid`: every Mermaid block of the tracked Markdown must parse and render with the pinned Mermaid 13); `actionlint` on the workflow file and `yamllint -d relaxed` on the workflow directory, where the long lines are warnings that do not fail the job. |
| `build` | `windows-latest` with clang-cl, `ubuntu-26.04` with g++ | Release build with Ninja, then `ctest --test-dir build --output-on-failure`. |
| `coverage` | `ubuntu-26.04` with clang | Builds `build/coverage` with `-DSLANGMATH_COVERAGE=ON` and runs `python tools/coverage.py --skip-build`. Fails when a test fails or no report is produced. |

The Windows build uses clang-cl 22 or newer: the LLVM component of Visual Studio 18 when it is
at least version 22.0.0, otherwise a downloaded LLVM 22.1.3. The STL of MSVC 14.52 rejects
older clang versions.

All checks, run locally from the repository root:

| Check | Local command | Needs |
|---|---|---|
| Formatting | `cmake --build build --target format-check` | `clang-format`; version 22.1.3 formats as CI does |
| cppcheck | `cmake --build build --target cppcheck` | `cppcheck` installed, and Ninja or Makefiles with a Clang or GNU compiler |
| ruff | `ruff check tools/ --output-format=concise` | |
| bandit | `bandit -r tools/ -q --skip B101,B314,B404,B405,B603,B607` | |
| actionlint, yamllint | `actionlint .github/workflows/build.yml` and `yamllint -d relaxed .github/workflows/` | |
| clang-tidy, classified | `python tools/check_tidy.py` or `ctest -R test_tidy` | a configured `build/` directory and the Visual Studio LLVM component |
| Architecture | `python tools/check_arch.py` or `ctest -R test_arch` | Python 3 |
| Seams | `python tools/check_seams.py --repo .` or `ctest -R test_seams` | Python 3 |
| Dead code | `python tools/check_dead.py --family ..` or `ctest -R test_dead` | Python 3 |
| Documentation references | `python tools/check_docs_refs.py . --strict` or `ctest -R test_docs_refs` | Python 3 |
| Mermaid diagrams (v13) | `node tools/mermaid/check_mermaid.mjs ..` or `ctest -R test_mermaid` after `npm ci` in `tools/mermaid` | Node 20 or newer |
| Coverage | `python tools/coverage.py` | the LLVM tools `llvm-profdata` and `llvm-cov`; the script configures and builds `build/coverage` itself |
| Build and all registered tests | `cmake --build build --target verify` | |
| Build, all registered tests, the formatting check, plain clang-tidy and cppcheck | `cmake --build build --target verify-full` | `clang-format`, `clang-tidy` and `cppcheck` installed, and Ninja or Makefiles with a Clang or GNU compiler |

The CMake targets `tidy` and `cppcheck` run the plain tools; `cppcheck` uses the settings in
`cmake/cppcheck.cmake` and the suppressions in `cppcheck.supp`. A check whose tool is not found
at configure time gets no target, and `verify-full` then runs without it and says nothing about
it, so on a new machine compare the configure output with the table above. The scripts are
described in [`tools/README.md`](tools/README.md), the architecture contract in
[`ARCHITECTURE.md`](ARCHITECTURE.md).

The documentation-reference check is part of CI: `tools/check_docs_refs.py` is the same
vendored engine in every repository of the family.

```powershell
python tools/check_docs_refs.py . --strict
```

It reads every tracked Markdown file except the ones in `skip_files` of
`.check-docs-refs.toml` — here `PLAN.md`, which records historical commands, generated artifacts
and external paths — and resolves against the clean checkout (`git ls-files`); a file that is not
yet added to git is neither scanned nor found, so add a new document before checking it. Every
relative link must resolve. A backticked token counts as a repository path, and must resolve as
well, when it starts with one of the configured `prefixes` (`tools/`, `include/`, `tests/`), ends
with one of the listed `extensions`, or contains a slash; a path under a sibling repository
(`Harmonia/...`) or under `build/` resolves by declaration (`siblings`, `generated`). Exit code 0
is clean, 2 means findings. The check is registered as the CTest test `test_docs_refs`
(label `analysis`) and runs as a step of the CI lint job.

## Conventions

- Header-only: no `.cpp` file and no dependency outside the standard library. Keep functions
  `constexpr` where practical. The code is plain scalar code; SIMD types in the style of
  DirectXMath are out of scope.
- The [naming rules](#naming-rules) are binding. The library stays a complete set: for every
  supported scalar there are vectors in sizes 2, 3 and 4, and a new scalar type is added as a
  full set at once.
- Free functions are generic over the concepts `vec`, `float_vec` and `square_mat`; there are no
  special cases for a single vector size. `transpose` and the matrix product are generic over all
  matrices. `determinant` and `inverse` stay specialized per size; do not collapse them into one
  generic inverse.
- Stored members, `size` constants, indices and signatures use `std::int32_t` and
  `std::uint32_t`, never bare `int` or `unsigned`. Vector elements keep `float` and
  `std::uint32_t`.
- A new header is added to the umbrella header `slang-math.hpp`.
- The tightly packed layout of every type is part of the contract. Indexing contiguous members
  as `(&x)[i]` is deliberate: it mirrors Slang element access and feeds `value_ptr`. Its known
  false positives are suppressed in the root `.clang-tidy`
  (`clang-analyzer-security.ArrayBound`) and in `cppcheck.supp` (`objectIndex`). The CMake
  `cppcheck` targets read that suppressions file; the cppcheck step of CI does not, so it prints
  these warnings and passes because none has severity `error`.
- A new function is added together with a round-trip or identity test in
  `tests/test_slang_math.cpp`. The few functions that have none yet are listed under open work
  in [`PLAN.md`](PLAN.md#open-work).
- Definition of done for a change: `ctest` passes and the build is warning-free. A compiler
  warning is a build failure: fix the cause, never silence it. Before a release, `verify-full`
  passes as well.
- A defect is fixed at once, in the code that owns it. It is never deferred and never documented
  away.
- An API addition is a minor version bump. A breaking rename is coordinated with the downstream
  repositories: all call sites in Aether, Harmonia, Theia and Hyperion migrate in the same change.
- Release order in the family: slang-math first, then Aether, then Harmonia, then Theia and
  Hyperion. Every tag is pushed to GitHub; after tagging, `git ls-remote --tags origin` and
  `git tag -l` must list the same tags. The downstream repositories raise their `GIT_TAG` pins
  in their own release commits.
- Commits are made per repository. Nothing is pushed unless asked for.
- No include cycles, and no include of anything from Aether, Harmonia, Theia or Hyperion.
- `ruff.toml` is identical in all five repositories and ruff findings stay at zero: fix the
  code, do not extend the ignore lists. `tools/check_dead.exceptions` lists justified findings
  only, with a reason; real dead code is deleted.
- Documentation follows the code: a relative link or a backticked file path in a Markdown file
  points to an existing file. `python tools/check_docs_refs.py . --strict` verifies this with the
  settings in `.check-docs-refs.toml`; it is registered as `test_docs_refs` and runs in CI
  ([Quality checks](#quality-checks)).

## Where to read more

- [`AGENTS.md`](AGENTS.md): the orientation for coding agents.
- [`ARCHITECTURE.md`](ARCHITECTURE.md): the detailed design and the module contract, the include contract of the headers, and how it is checked.
- [`PLAN.md`](PLAN.md): open work, known limitations and release history.
- [`tools/README.md`](tools/README.md): every tool: what it does, how to call it and how to read its output.
- [Slang user guide, conventional language features](https://shader-slang.com/slang/user-guide/conventional-features.html): the vector and matrix types, and the two swizzle sets `xyzw` and `rgba` (not GLSL's `stpq`).
- [Slang user guide, matrix layout](https://shader-slang.com/slang/user-guide/a1-01-matrix-layout.html): the default layouts, the `-matrix-layout-row-major` option and the two `mul` conventions.
- [HLSL matrix packing](https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/dx-graphics-hlsl-per-component-math): the `row_major` and `column_major` storage qualifiers.
- [Rodrigues' rotation formula](https://en.wikipedia.org/wiki/Rodrigues%27_rotation_formula): used by `rotate` and by rotating a vector with a quaternion.
- [Quaternion to rotation matrix](https://www.euclideanspace.com/maths/geometry/rotations/conversions/quaternionToMatrix/): used by `toFloat4x4`.
