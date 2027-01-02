# Testing Qilarium

Run these commands from the repository root with CMake 3.20+ and a C++20 compiler.
The CLI suite uses Bash or sh. On Windows, pass `"-DQILARIUM_SHELL=C:/Program Files/Git/bin/bash.exe"` when configuring.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release -DQILARIUM_REQUIRE_SHELL=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Append `-L ui` for diagnostics, `-L regression` for past bugs or `-R reverse-overload` for a single case.
Use `-N` to list matching tests.

## Testing the CLI

The [CLI tests](cli/) exercise routing, streams, command arguments, source
loading and output formatting in C++. The shell tests run the built executable.
Use `ctest --test-dir build -C Release -R '^(cpp|cli|compile\.embedded)$' --output-on-failure`
to run the C++ suite and the available CLI integration tests.

With GNU Make, run `make test FILTER=Cli` for the C++ CLI tests and
`make test FILTER=cli` for the shell command checks. Declare new handlers in
[Builtins.hpp](../src/include/cli/commands/Builtins.hpp) and add them to the
[command registry](../src/core/cli/routing/CommandRegistry.cpp).

## Adding a language test

Place a `.qlm` program in one of the directories below and rebuild. CMake discovers it automatically.

| Directory | Expected behavior |
| --- | --- |
| `run-pass` | Successful execution or inspection |
| `ui` | Specific language diagnostic |
| `run-fail` | Specific runtime failure |
| `regression` | Reproduces a previously fixed bug |
| `stress` | Exercises large inputs or long runs |
| `performance` | Checks results for repeatable workloads. CTest reports elapsed time. |

By default each test starts a new process with `qilarium run`. Use a filename ending in
`.check.qlm`, `.tokens.qlm`, `.ast.qlm` or `.trace.qlm` to select another CLI command.

Replace the final `.qlm` extension with `.stdin`, `.stdout` or `.stderr` to supply input or
expected output. An absent file means an empty stream. Output must match exactly, including
the final newline. The runner normalizes CRLF and replaces absolute source paths in diagnostics
with the source filename.

The `ui` and `run-fail` suites require nonempty `.stderr` and exit code 1. A deferred
`.deferred.check.qlm` case in these suites expects 3. All other suites expect 0.
See [reverse-overload.qlm](ui/operators/reverse-overload.qlm) and its
[expected diagnostic](ui/operators/reverse-overload.stderr).

## Continuous integration

Pull requests run the four native builds without stress or performance tests.
Pushes to `main`, tags matching `v*` and manual runs of `all` add Linux ARM64 and
sanitizer jobs. Use **Run workflow** to select a single suite. The distribution test
installs the project, archives it, extracts it to a new path and runs the installed CLI.

## Standalone executable packaging

When CMake finds `clang++` and a shell, CTest registers `compile.embedded`.
It checks packaging with paths containing spaces, explicitly bundled nested
imports, runtime grammar/type changes, runtime diagnostics and compiler failure
without destroying the previous executable. The source files are removed before
launching the executable. With GNU Make, run `make compile-test` (optionally
`CLANG_DRIVER=/path/to/clang++`).
