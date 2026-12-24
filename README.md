# NovaC

Interpreted language engine in C++20. Custom syntax, bit-exact types, and memory currently being integrated.

## Getting Started

```sh
make
./bin/novac examples/exemple.nc
make check
```

`make check` runs the C++ tests, both demo targets and the CLI regression
tests. Run them separately with `make test`, `make generic-demo`,
`make legacy-demo` or `make test-cli`. The latter uses `sh` and `mktemp`.

`app/main.cpp` defines the generic demonstrations, including
an AST-free interpreter with variables, assignments, arithmetic, conditions,
blocks and loops. The interpreter parses the entire file before execution.
For `examples/exemple.nc` it prints `total = 42` and `x = 5`. This example
uses a demonstration grammar. The generic demo runs additional self-checks
that expect the bundled example and its results.

Declare variables with `set` before assigning or reading them. The generic
interpreter reports the input path, line, column and diagnostic code for
unknown variables, duplicate declarations and integer overflow. Names in
unexecuted branches are only looked up if the branch runs.

The historical demonstration in `app/legacy.cpp` uses an AST and the Atomic,
Essentials, Types and Memory modules. Its regression fixture uses a different
grammar. Run it with the legacy flag:

```sh
./bin/novac --legacy tests/fixtures/legacy-demo.nc
```

In the AST parser, string literals keep their quotes for syntax matching.
Use `token.text` for their decoded contents and `token.syntaxText()` to
compare spellings. The Essentials program uses the current function registry
entry point at evaluation time, with `mainFunctionName` as its default.
