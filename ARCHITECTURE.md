# Architecture

slang-math is a flat, single-module header library: one layer with one module, so there is no
layering between internal parts to enforce. Two rules apply and are checked against the code:

1. No cyclic `#include` dependencies. The check works per file: any group of headers that include
   each other in a cycle fails, also when the cycle happens to compile.
2. Nothing from downstream. slang-math is the root of the rendering family: no header may include
   anything from Aether, Harmonia, Theia or Hyperion.

The same check also fails a header that belongs to no module, a file of 1000 lines or more, and a
diagram section that no longer matches the contract.

This document is the contract. `tools/check_arch.py` reads the `arch` block below, extracts the
include graph of the headers under `include/` and compares the two. The diagrams in the next
section are generated from the contract and are not edited by hand.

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

## What the contract lines mean

| Line | Meaning |
|---|---|
| `scan: include` | Only the headers under `include/` are part of the contract. The tests and tools are consumers and are not scanned. |
| `extensions: .hpp, .h` | The scanned file types. |
| `exclude: build, _deps, .git` | Directories whose path contains one of these names are skipped. |
| `unclassified: error` | A scanned file that belongs to no declared module fails the check. |
| `external:` | Empty. No include is treated as an allowed include of another repository; the family repositories are forbidden instead. |
| `forbidden: harmonia, aether, theia, hyperion` | An include path that starts with one of these names fails the check. |
| `quotes_relative: true` and `repo_fallback: false` | A quoted include is resolved relative to the including file only. |
| `cycles: true` | Include cycles are violations. |
| `unresolved: info` | A quoted include that resolves to no file is listed by `--report` only; it is not a violation. |
| `within_layer: deny` | An include edge between two declared modules has to be listed with an `allow` line. With a single module this has no effect. |
| `kind: library` | A module without consumers inside this repository is normal for public API and is not reported as a smell. |
| `header_size: error` | A header with 1000 lines or more fails the check. |
| `smells: report` | The refactoring smell proxies are listed with `--report` and `--json`; they never fail the check. |
| `namespace_root:`, `namespace_module:`, `namespace_require:` | All three are empty, so the namespace rule is off. |
| `layer slang-math` | The single layer. |
| `module slang-math in slang-math` | The single module; every scanned file belongs to it. |

## Running the check

```powershell
python tools/check_arch.py            # check the code against this document
python tools/check_arch.py --report   # also print the layer, the declared and measured edges, and smells
python tools/check_arch.py --json     # the same summary as JSON
python tools/check_arch.py --diagram  # regenerate the marked diagram section from the contract
```

ctest runs the check as `test_arch` (label `analysis`), with explicit `--repo` and `--doc`
arguments, on machines where the check-arch engine is installed under the user's skills
directory. Exit codes: 0 clean, 1 violations, 2 the contract cannot be parsed or is
inconsistent, 77 nothing to scan.

A clean run prints one line that starts with `architecture clean`. Otherwise it prints
`N architecture violation(s):` followed by one line per violation, for example
`include cycle: include/slang-math/a.hpp <-> include/slang-math/b.hpp`.

## Changing the contract

- A new header under `include/` needs no change: it belongs to the module by its path.
- After editing the `arch` block, run `python tools/check_arch.py --diagram`. The check compares
  the marked diagram section with what the contract generates and reports `DIAGRAM DRIFT` when
  they differ.
- The tool parses every block of this kind in the document. Keep it the only one.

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
type is complete.
