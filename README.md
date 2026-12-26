# NovaC

Interpreted language engine in C++20. Custom syntax, bit-exact types, and memory currently being integrated.

## Build and test

- `make` builds `lib/libNovaC.a` and `bin/novac`.
- `make test` runs the C++ tests and CLI regression checks. The CLI checks use `sh` and `mktemp`.
- `make clean` removes `build/`, `lib/` and `bin/`.

Run a source file with `./bin/novac <source.nc>`. The interpreter parses
the entire file before execution.

Declare variables with `set` before assigning or reading them. The generic
interpreter reports the input path, line, column and diagnostic code for
unknown variables, duplicate declarations and integer overflow. Names in
unexecuted branches are only looked up if the branch runs.

The `--legacy` option selects the AST interpreter in `app/legacy.cpp`,
which uses the Atomic, Essentials, Types and Memory modules.

In the AST parser, string literals keep their quotes for syntax matching.
Use `token.text` for their decoded contents and `token.syntaxText()` to
compare spellings. The Essentials program uses the current function registry
entry point at evaluation time, with `mainFunctionName` as its default.