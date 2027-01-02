# Qilarium 2.2.1 validation and scope

The release was built from source with GCC 14.2.0, GNU Make and C++20
on Linux x86-64. The version header supplies the CLI and CMake project
version. The executable reports `Qilarium 2.2.1`.

## Regression checks

The Windows Release log showed a failed comparison with `s12` in
`LanguageSemantics.SharedScalarPolicyTracksLiteralRoles`. On GCC,
AddressSanitizer reported a stack use after scope at the same comparison.
The old `CHECK_EQ` saved a reference to a string inside a temporary
`std::optional<TypeId>`. The optional expired before the comparison.

The helper now compares both arguments in a single call, keeping temporary
owners alive through diagnostic formatting. The original expression passed
under AddressSanitizer with the new helper. The literal test also keeps the
optional and checks its presence. Framework tests cover both operand
positions, single evaluation and failure messages.

There are now two `LanguageBuilder::materialize` overloads. A typed function
pointer selects the two-argument factory from 2.1.0 or the three-argument
factory from 2.2.0. An untyped address such as
`auto f = &LanguageBuilder::materialize` is ambiguous. See the
[host example](types-2.2.1.md#host-api-and-implementation-map).
Rebuild C++ clients against the current headers when upgrading from 2.1.0.
The factory checks do not guarantee binary compatibility of all public types.

The compatibility test compiled a pointer against each historical header
and linked both to the current library. The calls used a definition built
with current headers.

## Test results

| Check | Result |
| --- | --- |
| C++ executable | 1,345 of 1,345 tests passed, including every test in the 2.2.0 log |
| Full AddressSanitizer build | 1,345 of 1,345 tests passed with stack lifetime checks enabled |
| Optimized C++ regression tests | 24 of 24 passed with GCC, `-O2 -DNDEBUG` and AddressSanitizer on the test code |
| C++ factory signatures | Pointers compiled against 2.1.0 and 2.2.0 headers linked and ran with 2.2.1 |
| QLM programs and diagnostics | 68 of 68 passed |
| Original 2.1.0 QLM fixtures | 52 of 52 passed |
| CLI integration | 80 of 80 checks passed |
| Public and internal header test layout | Passed |
| Handbook, including compiled C++ hosts | 117 of 117 cases passed |
| Standalone executable packaging | Passed using the GCC driver |
| Geometry module | Interpreted and standalone output matched byte for byte |
| Scalar and Gray code examples | Passed |

The 52 earlier QLM cases were rerun separately. They overlap the current
suite. The 24 optimized tests are also part of the full C++ suite.
The full sanitizer build instrumented both the library and the tests.
LeakSanitizer could not run under process tracing in this environment.
The successful AddressSanitizer run used `detect_leaks=0` and
`detect_stack_use_after_return=1`. No project or CI setting was changed
to disable checks.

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
