# Qilarium 2.2.0 validation and scope

The sources were compiled with GCC 14.2.0, GNU Make and C++20 on Linux x86-64.
The CLI reports `Qilarium 2.2.0`. A separate build directory started with
only source files, tests, examples and build instructions. The final source
and test files were compared against that tree.

| Check | Result |
| --- | --- |
| C++ executable | 1,342 of 1,342 tests passed |
| QLM programs and diagnostics | 68 of 68 passed |
| CLI integration | 80 of 80 checks passed |
| Public and internal header test layout | Passed |
| Handbook, including compiled C++ hosts | 117 of 117 cases passed |
| Standalone executable packaging | Passed using the GCC driver |
| Geometry module | Interpreted and standalone output matched byte for byte |
| Scalar and Gray code examples | Passed |

The QLM programs used the six suites discovered by `tests/runner/Discover.cmake`.
They ran through the CLI with the fixture directory as working directory,
the specified command and input, and checks for exit code, output and errors.
They were run directly because CMake was unavailable. The executable
packaging checks used `tests/cli/compile.sh` with `g++` through the driver
option. This run did not exercise Clang, CMake/CTest, the installation and
distribution checks, Windows or macOS. Doxygen was unavailable. The offline
header index was regenerated.

## What was checked across the two interfaces

- A source-defined signature and its ranked conversion were queried from
  C++ through `resolveOperationDetailed`. The interpreter selected the same
  handler. A signature installed by C++ also ran from QLM.
- A native four-bit storage capability was exercised in a standalone scalar
  and inside a packed field. Host writes and physical reads round-tripped.
- The two parsers preserved the suffix of `17_u5`. The type resolver and
  the interpreter agreed on the result. A new default integer role changed
  unsuffixed literals while preserving old bindings.
- Negative cases include ambiguous costs, an explicit-only edge, an invalid
  codec result, a width mismatch, field overlap, reserved type names,
  invalid argument counts, disallowed writes to constants and failed
  installation without publishing a revision.
- Nested packed fields were accessed through a pointer retained across a
  whole-value assignment. Copy independence and padding were checked.

## What still requires native support

| Boundary | Practical effect |
| --- | --- |
| Arithmetic domain | Built-in integer arithmetic uses signed 64-bit intermediates. Unsigned declarations support 1–63 bits, fixed point supports up to 53 bits and the floating formats are binary32 and binary64. A wide opaque pattern retains all bits. A wide signed layout alone does not provide arbitrary-precision arithmetic. |
| Host ABI and managed objects | `runtime::Value` carries native arguments, return values and managed data. Numeric and packed program cells use bit storage. Text, references, dynamic lists and ordinary structures retain specialized storage or ownership rules. |
| Extension model | QLM can supply named handlers, bit codecs and field layouts. Arbitrary C++ implementations of `TypeCapability` or `OperationSemanticRule`, native lifecycle hooks and parser callbacks still require a C++ host. |
| Revision and control semantics | Qualified identities are semantic keys. Physical storage belongs to the defining snapshot. Pointer and array construction, lvalue checks, short-circuit evaluation and statement sequencing remain responsibilities of the interpreter. |
| Static analysis | `check` reads the initial grammar without executing imports or installing runtime declarations. For `examples/affine.qlm` it reports 12 deferred regions and exits with status 3. Use `run` for the full program. |
| Inferred result types | A legacy overload with an inferred result exposes a provisional operand type to the host. Use an explicit result contract for reliable static queries. |

## Reproduce the main checks

```sh
make -j4 bin/novac bin/tests
./bin/novac --version
make test
make -j4 doc-test
sh tests/cli/compile.sh ./bin/novac g++
./bin/novac run examples/affine.qlm
./bin/novac run examples/scalars.qlm
./bin/novac run examples/encoding.qlm
```

The Make build retains the existing `bin/novac` path. For CMake installations
use the `qilarium` executable. The [testing guide](../tests/README.md)
describes the complete CTest procedure and suite filters.
