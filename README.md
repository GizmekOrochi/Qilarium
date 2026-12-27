# NovaC

A modular C++20 interpreter with versioned language features, reflection and typed memory.

## Build and run

Use a C++20 compiler and GNU Make. Run the following in the project root.

```sh
make -j4
./bin/novac main.nc
./bin/novac -e 'int n=6; n*7'
./bin/novac --help
```

The default build creates `lib/libNovaC.a` and `bin/novac`. Use `make clean` to remove
`build/`, `lib/` and `bin/`. The CLI entry point is `app/main.cpp`.

| Command after `./bin/novac` | Behavior |
| --- | --- |
| `FILE`, `run FILE`, `--language FILE` | Run NovaC. A parameterless main runs after top-level statements unless called explicitly. |
| `eval CODE`, `-e CODE`, `--eval CODE` | Evaluate inline code and display the last non-void result if present at exit. |
| `check FILE` | Check static V0 syntax without executing code, resolving imports or reading program input. |
| `tokens FILE` | List V0 tokens, locations and escaped spellings. |
| `ast FILE` | Show the V0 syntax tree, including deferred regions. |
| `trace FILE` | Run the program. Write its output to stdout and execution units, parent links and revisions to stderr. |
| `repl` | Keep bindings, functions and syntax revisions across interactive submissions. |
| `--help`, `--version` | Show usage or print the project version. |

Use `-` for source on stdin with run, check, tokens, ast or trace. Use `-- FILE`
to run a filename beginning with a dash or matching a command. File imports are
relative to the importing file and must resolve inside the entry directory.
Inline evaluation, piped sources and the REPL have no filesystem resolver.
For programs using `input()`, pass a filename so stdin remains available.

The REPL accepts multiline blocks and optional final semicolons on expressions.
Use `:version`, `:history`, `:reset`, `:cancel`, `:help` or `:quit`.
An error leaves the session open. It does not roll back earlier writes.

Exit codes are 0 for success, 1 for input or language errors, 2 for usage errors
and 3 for an incomplete `check`. The process reports interpreter status, independent
of a guest main's return value. Static inspection uses V0 syntax, including in
uncalled bodies. It cannot verify types, runtime behavior or grammar installed by
executing the program. When inspection detects a region that depends on a grammar
change, `check` reports a partial analysis and `ast` prints a `Deferred` node with a
warning. Use `trace` to inspect the path actually taken.

## Tests

```sh
make -j4 test
make test FILTER=language/features/operators
make test FILTER=assets/memory
make test FILTER=cli
./bin/tests --list Inspection
./bin/tests ArithmeticFeature.TruncatingSignedDivision
```

The C++ runner matches a case-sensitive substring of the file path or
`Suite.Case` and returns 2 for an unmatched filter. Run `make test` before using
`bin/tests` directly. CLI integration cases use the built executable, POSIX sh,
mktemp and temporary fixtures in build/.

Each public `src/include/<path>/Name.hpp` maps to
`tests/<path>/Name_tests.cpp`. The layout check in `make test` rejects missing or
empty suites. Cross-component regressions live alongside the suites for the
affected module. Shared fixtures live in `tests/support/` and command tests in
`tests/cli/`.

## Versioned language

```cpp
int hits = 0;
void install() { language.grammar.add("repeat"); }
void test() {
    install();
    repeat 5 times { hits++; }
}
test();
print(hits);
```

Include `<NovaC.hpp>` and link against `lib/libNovaC.a` to embed the interpreter.

```cpp
novac::language::Language language(novac::language::standardLanguage());
auto vm = language.interpreter();
vm->run({"a", "a.nc", "int x=7;"});
auto answer = vm->run({"b", "b.nc", "return 6*x;"}).asInt();
```

Each interpreter owns its globals and call frames. Its active version is
available through `vm->version()`. A language branch can select that revision
with `language.activate(vm->version())`. Branches share history. Serialize host
calls when sharing a history across threads.

- `reflect(x).get()`, `reflect(x).get("value")` and `reflect(x).set("value", 8)` inspect or change program data.
- `language.types.int.size = 8;` creates a revision. `V0::type::int.size` retains the root width. A structure containing an updated type receives a new type identity.
- `language.conversions.add("V0::int", "int");` declares a direct conversion. Operator overloads use ordered pairs. See `tests/novac/language/features/metaprogramming/ConversionDefinitionFeature_tests.cpp` for runnable cases.
- Each loop iteration starts with the entry grammar. The loop restores that version at exit, including on a transfer of control. Program writes persist according to lexical scope.
- `V0::functions::f(...)` selects historical source and interprets its body under the active rules. `V0::interpret("return 2+3;")` selects historical rules.
- Integer layout widths are independent of the evaluator's signed 64-bit arithmetic limit. Floating-point calculations use C++ `double`. Pointers refer to checked program cells. Host code can allocate bit-addressable storage separately with `ProgramState::memory`.
- Grammar extensions written in NovaC support aliases, repeat blocks, calls to custom statement handlers and infix operators. Use C++ features for additional lexer, parser or boundary callbacks.
