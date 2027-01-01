# Architecture

slang-math is a library by purpose: a flat, header-only C++20 math library with one module and
no layering to enforce. This document describes its place in the rendering family, the contract
its headers follow, and the include rules that are checked against the code. How the library sits
in the whole engine (the five repositories, the layer stack of the engine) is described once, in
[Harmonia's ARCHITECTURE.md][harmonia-arch]; this document does not repeat it. The functions
themselves are specified in [README: Functions](README.md#functions).

## Place in the family

slang-math is the root of the dependency chain slang-math → Aether → Harmonia → Theia and
Hyperion. Aether and Harmonia fetch it with CMake `FetchContent` at the tag `v1.0.0-pre-alpha`
and link `slang-math::slang-math` publicly, so Theia and Hyperion receive it through Harmonia.
Every consumer includes the umbrella header `<slang-math/slang-math.hpp>` and nothing else; the
37 symbols of namespace `sm` that the family uses are the vector, matrix and quaternion types
(`float2`, `float3`, `float4`, `float3x3`, `float4x4`, `quaternion`, `uint2`, `uint3`, `uint4`),
the transform builders (`trs`, `lookAt`, `perspective` and their inverses, `angleAxis`,
`rotate`, `identity`), the vector helpers (`dot`, `cross`, `length`, `normalize`, `saturate`,
`clamp`, `min`, `max`, `radians`, `degrees`, `exp`, `log`, `inverse`, `inverseTranspose`,
`toQuaternion`, `conjugate`, `slerp`, `pi`). Aether re-exports the types as `Vec2`, `Vec3`,
`Vec4`, `Quat` and `Mat4`. The library includes nothing of the family and nothing outside the
standard library (`<algorithm>`, `<cmath>`, `<concepts>`, `<cstdint>`, `<numbers>`).

The library exists for one reason: the host code of the family needs vector, matrix and
quaternion types that are named and laid out like the Slang types of its shaders, which are
compiled with `-matrix-layout-row-major`. A host `float4x4` therefore uploads without a
transpose, `m[row][col]` means the same as in Slang, `M * v` is Slang `mul(M, v)` and `v * M` is
`mul(v, M)`.

[harmonia-arch]: https://github.com/McNopper/Harmonia/blob/main/ARCHITECTURE.md

Two rules apply and are checked against the code:

1. No cyclic `#include` dependencies. The check works per file: any group of headers that include
   each other in a cycle fails, also when the cycle happens to compile.
2. Nothing from downstream. slang-math is the root of the family: no header may include
   anything from Aether, Harmonia, Theia or Hyperion.

The same check also fails a header that belongs to no module, a file of 1000 lines or more, and a
diagram section that no longer matches the contract.

The diagrams below are generated from the contract by `tools/check_arch.py --diagram`, compared
with it on every run and not edited by hand. For a one-module library they state the obvious, and
that is their purpose: the contract has nothing to layer.

<!-- check_arch: diagram BEGIN -->
### the layers

```mermaid
block-beta
    columns 1
    slang_math["slang-math"]
```

### layer slang-math - the modules

```mermaid
block-beta
    columns 1
    slang_math["slang-math"]
```
<!-- check_arch: diagram END -->

## The machine contract

```arch
scan: include
extensions: .hpp, .h
exclude: build, _deps, .git
unclassified: error
external:
forbidden: harmonia, aether, theia, hyperion
quotes_relative: true
repo_fallback: false
cycles: true
namespace_root:
namespace_module:
namespace_require:
unresolved: info
within_layer: deny              # undeclared same-layer edges: violations
kind: library                   # public API surface: volume judged per file
header_size: error               # the standing bloat rule (hard gate)
smells: report                 # report-only: informational signals, not gate failures

layer slang-math

module slang-math in slang-math
```

The keys of the block mean the same in every repository of the family;
[Harmonia's ARCHITECTURE.md, The machine contract][harmonia-contract] explains them.
slang-math-specific lines:

- `scan: include`: only the headers under `include/` are part of the contract. The tests and
  tools are consumers and are not scanned.
- `external:` is empty: no include is treated as an allowed include of another repository; the
  family repositories are forbidden instead.
- `forbidden: harmonia, aether, theia, hyperion`: an include path that starts with one of these
  names fails the check. This is rule 2 above.
- `kind: library`: a module without consumers inside this repository is normal for public API
  and is not reported as a smell.
- `within_layer: deny` has no effect with a single module, and the namespace knobs are empty.

[harmonia-contract]: https://github.com/McNopper/Harmonia/blob/main/ARCHITECTURE.md#the-machine-contract

## The library contract

The code fixes the following, and the test suite of [README: Build and test](README.md#build-and-test)
holds it:

| Aspect | Contract |
|--------|----------|
| Namespace | `sm`, with internal helpers in `sm::detail` |
| Names | Slang and HLSL names, one spelling per operation: `lerp` (not `mix`), `frac` (not `fract`), `toFloat3x3` (not `mat3`). Functions named like a `<cmath>` function exist for vectors only; scalar callers use `std::`. `isnan`, `isinf` and `isfinite` are never defined in `sm`; the classification functions are `any_nan`, `any_inf` and `all_finite` |
| Coordinate system | Right-handed with a zero-to-one depth range only, so `lookAt` and `perspective` carry no `RH` or `ZO` suffix |
| Types | `float2`, `float3`, `float4` with `x y z w` and the `r g b a` aliases; `uint2`, `uint3`, `uint4`; `float2x2`, `float3x3`, `float4x4`; `quaternion` as `x y z w`. Sizes, indices and signatures use `std::int32_t` and `std::uint32_t`, never bare `int` or `unsigned` |
| Matrices | Row-major `rows[N]`, so `m[row][col]` is the Slang meaning and `value_ptr(m)` uploads without a transpose; `M * v` and `v * M`; `m1 * m2` generic over the concept `square_mat`; `determinant` and `inverse` specialized per size; `inverse` returns the identity when a determinant or pivot is below `kSingularEpsilon` |
| Constructors | Component constructors are implicit; splats and matrix diagonals are `explicit` |
| Identity and comparison | `T::identity()` for matrices and the quaternion; `==` only |
| Quaternions | Identity `{0, 0, 0, 1}`; `slerp` falls back to a normalized lerp above `kSlerpParallelThreshold` |
| Functions | Free functions generic over the concepts `vec`, `float_vec` and `square_mat`; `[[nodiscard]] inline noexcept`; `constexpr` for the helpers that need no `<cmath>` (`dot`, `min`, `max`, `clamp`, `saturate`, `lerp`, `reflect`, `transpose`, `determinant`, the operators), plain `inline` for the rest |

## How the headers include each other

The contract has one module, so the order below is a convention of the code and not checked.
It keeps the graph free of cycles. Direct includes from this library:

| Header | Includes |
|---|---|
| `operators.hpp` | none |
| `float2.hpp` | `operators.hpp` |
| `float3.hpp` | `float2.hpp`, `operators.hpp` |
| `float4.hpp` | `float3.hpp`, `operators.hpp` |
| `uint2.hpp`, `uint3.hpp`, `uint4.hpp` | `operators.hpp` |
| `float2x2.hpp` | `float2.hpp` |
| `float3x3.hpp` | `float3.hpp` |
| `float4x4.hpp` | `float4.hpp` |
| `quaternion.hpp` | `float3.hpp`, `float3x3.hpp`, `float4x4.hpp` |
| `functions.hpp` | `float2.hpp`, `float2x2.hpp`, `float3.hpp`, `float3x3.hpp`, `float4.hpp`, `float4x4.hpp`, `operators.hpp` |
| `transform.hpp` | `float2x2.hpp`, `float3.hpp`, `float3x3.hpp`, `float4x4.hpp`, `functions.hpp`, `quaternion.hpp` |
| `slang-math.hpp` | every other header |

`operators.hpp` includes no type header. Every vector header can therefore include the generic
operators, and the operator templates are instantiated only at the call site, where the vector
type is complete. The umbrella header includes the others alphabetically; each header includes
its own prerequisites, and every header carries an include guard.

## Running the check

```powershell
python tools/check_arch.py            # check the code against this document
python tools/check_arch.py --report   # also print the layer, the declared and measured edges, and smells
python tools/check_arch.py --json     # the same summary as JSON
python tools/check_arch.py --diagram  # regenerate the marked diagram section from the contract
python tools/check_seams.py --repo .  # the seam gate: the include rules of tools/check_seams.toml
```

ctest runs the check as `test_arch` (label `analysis`), with explicit `--repo` and `--doc`
arguments, in every checkout: the engine is vendored in `tools/`, and the CI lint job runs the
same command. Exit codes: 0 clean, 1 violations, 2 the contract cannot be parsed or is
inconsistent, 77 nothing to scan. The output lines are described in
[tools/README.md](tools/README.md).

## Changing the contract

- A new header under `include/` needs no change: it belongs to the module by its path. A new
  header is also added to the umbrella header `slang-math.hpp`.
- After editing the `arch` block, run `python tools/check_arch.py --diagram`. The check compares
  the marked diagram section with what the contract generates and reports `DIAGRAM DRIFT` when
  they differ.
- The tool parses every block of this kind in the document. Keep it the only one.
- How to change a contract, with the procedure and the `--derive` draft, is the same in every
  repository of the family; [Harmonia's ARCHITECTURE.md][harmonia-change] describes it once.

[harmonia-change]: https://github.com/McNopper/Harmonia/blob/main/ARCHITECTURE.md#changing-the-contract
