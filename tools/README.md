# Tools

Python 3 scripts that support the development of slang-math. Run them from the repository root.
They do not modify tracked files, with one exception: `check_arch.py --diagram` rewrites the
marked diagram section of `ARCHITECTURE.md`.

| Script | Purpose | ctest entry |
|---|---|---|
| `check_arch.py` | Compares the include graph of the headers with the contract in `ARCHITECTURE.md`. | `test_arch` |
| `check_docs_refs.py` | Checks every tracked Markdown file: relative links and, with `--strict`, backticked repository paths must resolve. | `test_docs_refs` |
| `check_dead.py` | Reports orphan headers, never-compiled sources and unused FetchContent declarations. | `test_dead` |
| `check_seams.py` | Checks the include lines of the headers and sources against the rules in `check_seams.toml`: the library includes nothing of the family. | `test_seams` |
| `check_tidy.py` | Runs clang-tidy over the compilation database and classifies the findings. | `test_tidy` |
| `coverage.py` | Builds the instrumented tree, runs the tests and prints a coverage report. | none |

`check_arch.py`, `check_docs_refs.py`, `check_dead.py` and `check_seams.py` are vendored copies of engines shared
by the repositories of the family; every repository runs its own copy, so no check depends on a
per-user installation. `check_dead.exceptions` holds the justified dead-code findings.

The ctest entries carry the label `analysis`, so `ctest -LE analysis` leaves them out. An entry
ends with exit code 77, which ctest reports as skipped, when a tool it needs is missing.
`test_arch`, `test_docs_refs`, `test_seams` and `test_check_seams` are registered in every checkout,
the three gates run as a step of the CI lint job;
`test_dead` is registered where the sibling checkouts exist next to the repository.

## Repository checks

The six scripts of this section are the repository checks that every repository of the family
carries.

### check_arch.py

The contract and what it enforces in this repository are described in
[`ARCHITECTURE.md`](../ARCHITECTURE.md).

```powershell
python tools/check_arch.py              # check the code against the contract
python tools/check_arch.py --report      # also print the measured module graph and smells
python tools/check_arch.py --json        # the summary as JSON
python tools/check_arch.py --diagram     # rewrite the marked diagram section of ARCHITECTURE.md
python tools/check_arch.py --selftest    # the engine's own test on synthetic fixtures
python tools/check_arch.py --derive --scan include --out <file>   # draft a contract from the measured graph
```

Options: `--repo DIR` is the repository to check (default: the directory above the script);
`--doc FILE` is the contract document (default: `ARCHITECTURE.md` at the repository root).

Output: one line `architecture clean (...)` when the code matches the contract. Otherwise
`N architecture violation(s):` followed by one line each, for example an include cycle or
`HEADER SIZE: include/slang-math/x.hpp (N lines; limit 1000)`. A document that cannot be parsed
gives `contract error: ...`.

Exit codes: 0 clean, 1 violations, 2 contract or usage error, 77 nothing to scan.

### check_docs_refs.py

Reads every tracked Markdown file except those in `skip_files` (here `PLAN.md`) and reports a
relative link that resolves to no file, and with `--strict` a backticked, path-like token that
names no tracked file. A backticked token is path-like when it starts with one of `prefixes`
(here `tools/`, `include/`, `tests/`), ends with one of `extensions` or contains a slash; a path
under a sibling repository (`siblings`) or under a `generated` prefix such as `build/` resolves
by declaration. The truth is the clean checkout (`git ls-files`); the settings are in
`.check-docs-refs.toml` at the repository root.

```powershell
python tools/check_docs_refs.py . --strict
python tools/check_docs_refs.py . --local      # accept generated artifacts in the working tree
python tools/check_docs_refs.py --selftest
```

Exit codes: 0 clean, 2 findings, 1 usage or I/O error, 77 selftest skipped.

### check_dead.py

Its CPU receipts run as `tools/test_check_dead.py` (`test_check_dead`, label `analysis`,
always registered): synthetic trees including a case-sensitive filesystem simulation, since a
scanner that lowercases paths must still open files by their exact on-disk case.

Three checks. Each finding is a hint and needs a decision before anything is deleted:

1. `orphan-headers`: headers that no scanned file includes.
2. `never-compiled`: `.cpp`, `.cc` and `.cxx` files that are neither listed in the newest
   `compile_commands.json` under the repository nor named in a CMake file. Without a configured
   build directory there is no database, and only the CMake test applies.
3. `fetchcontent`: names passed to `FetchContent_Declare` but never to
   `FetchContent_MakeAvailable` or `FetchContent_Populate`.

```powershell
python tools/check_dead.py              # this repository
python tools/check_dead.py --family ..  # as ctest runs it (test_dead)
python tools/check_dead.py --report     # also print the scan roots and file counts
```

Options: `--repo DIR` is the repository to check (default: the directory above the script);
`--family DIR` is the directory that holds the sibling repositories.

The scan covers every top-level directory with C or C++ sources, here `include/` and `tests/`.
With `--family DIR`, a header without a consumer in this repository gets a second chance: when a
repository under DIR includes it, the line
`info  cross-repo consumer: <header> (consumed by <repositories>)` is printed and the header is
not a finding.

Output: one line per check, `PASS <check>: 0` or `FAIL <check>: <n>` followed by the findings,
then `check_dead: clean` or `check_dead: N finding(s) ...`.

A finding is justified in `tools/check_dead.exceptions`, one entry per line:
`<check> <path or name> <reason>`. Lines starting with `#` are comments.

Exit codes: 0 clean, 1 findings, 77 nothing to scan.

### check_seams.py

The seam gate (the same file in every repository of the family). A seam is an interface two
parts of the family agree on; the gate turns the major seams (Harmonia's architecture plan,
"Architecture seams") into include rules, so a seam is checked on every build instead of
remembered. The rules live in the per-repository contract `tools/check_seams.toml` as
`[[seam]]` tables (`name`, `scope`, `forbidden`, `allowed`, `permitted`); nothing is
per-repository in the script. In this repository one rule holds: the base layer includes
nothing of the family - no `aether/`, `harmonia/`, `theia/` or `hyperion/` include in any
source or header. A clean run ends with `check_seams: clean (<n> files, <n> rule(s))`.

```powershell
python tools/check_seams.py --repo .
python tools/test_check_seams.py
```

Exit codes: 0 clean, 1 findings or a broken contract, 77 no contract or nothing scanned.
`ctest` registers the script as `test_seams` and its receipts as `test_check_seams` (label
`analysis`); the CI lint job runs the same command.

### check_tidy.py

Runs clang-tidy in parallel over every project translation unit in
`build/compile_commands.json` (default: `min(cpu_count - 2, HARMONIA_CPU_THREADS)`, the family's CPU headroom cap - half of
the machine's logical CPUs and at most 8, or the whole-number value of `HARMONIA_CPU_THREADS`
between 1 and 1024) and
classifies the findings. Translation units of fetched dependencies are skipped.

```powershell
python tools/check_tidy.py                                   # database: build/compile_commands.json
python tools/check_tidy.py --db <dir>/compile_commands.json --jobs 8
```

clang-tidy is looked up in the LLVM component of the newest Visual Studio installation (through
vswhere), then at a fixed Visual Studio path. Elsewhere the script prints `clang-tidy not found`
and exits with 77.

The classification follows `WarningsAsErrors` in `.clang-tidy`:

| Finding | Effect |
|---|---|
| `clang-diagnostic-*`, `clang-analyzer-*`, `bugprone-*` | fail the run |
| every other check (`modernize-*`, `performance-*`, `portability-*`) | listed under `report-only findings (not failing)` |

The only project translation unit is the test target, so clang-tidy analyzes the headers with
the profile next to that target, `tests/.clang-tidy`: the root profile without
`clang-analyzer-*` and without two further `bugprone-*` checks,
`bugprone-unchecked-optional-access` and `bugprone-random-generator-seed`. The header comment of
that file gives the reasons. A `clang-analyzer` finding can therefore not appear in a run here.

Output: the report-only summary (the ten most frequent checks), then either
`ERROR-CATEGORY FINDINGS (n)` with one `file:line:col: message [check]` line each, or
`clang-tidy clean (N translation units scanned; log: ...)`. The complete output of every
translation unit is written to `clang_tidy.log` next to the database.

Exit codes: 0 clean, 1 error-category findings, 77 clang-tidy or the database is missing.

### coverage.py

Runs the coverage lane for a build configured with `-DSLANGMATH_COVERAGE=ON`:

1. Unless `--skip-build` is given, configures the build directory with
   `-DSLANGMATH_COVERAGE=ON` and builds it. Generator, compilers and toolchain file are taken
   from `build/CMakeCache.txt` when a main build exists.
2. Runs the tests (`ctest -LE analysis`) with `LLVM_PROFILE_FILE` set, so that every test process
   writes a raw profile into `<build>/coverage-profiles/`.
3. Merges the profiles into `merged.profdata` and prints the `llvm-cov report` of the headers
   under `include/` for every test binary.

```powershell
python tools/coverage.py                 # configure and build build/coverage, then report
python tools/coverage.py --skip-build    # only test and report; build/coverage already configured
python tools/coverage.py --build <dir> --show   # another build directory; llvm-cov show instead of report
```

`llvm-profdata` and `llvm-cov` are looked up next to the compiler of the coverage build first,
then on the PATH. The CMake option also accepts GCC (it adds `--coverage`), but the script still
needs these two LLVM tools.

Output: every command it runs (prefixed with `+`), the ctest output, then the llvm-cov report
with its `TOTAL` line for `include/`.

Exit codes: 0 report produced, 1 a build or test step failed or no profile or test binary was
found, 77 `llvm-profdata` or `llvm-cov` not found, 2 usage error.

### check_mermaid.mjs

The diagram gate. `tools/mermaid/` pins Mermaid 13 (`package.json`, `package-lock.json`); install
it once with `npm ci` in that directory. The script parses and renders every Mermaid block of
the tracked Markdown files of the repository with Mermaid v13 and the grid layout, so a diagram
that does not render fails before it is pushed.

```text
node tools/mermaid/check_mermaid.mjs ..            # the whole repository
node tools/mermaid/check_mermaid.mjs .. --only=<file:line substring>   # a subset
node tools/mermaid/check_mermaid.mjs .. --svg=<dir>                   # also write the rendered SVGs
```

Output: one line per block (`OK` or `FAIL` with the parser message and the block's file and line),
then the counts. Exit codes: 0 clean, 1 a block failed, 2 usage or an unclosed fence. The CI lint
job runs it as the step "Mermaid diagrams (v13)"; ctest registers it as `test_mermaid` (label
`analysis`) where Node and the install exist.

