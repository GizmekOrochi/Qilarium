# Qilarium CLI

[`main.cpp`](../main.cpp) adapts process arguments and standard streams.
[`CliController`](CliController.cpp) runs a command and converts errors into
diagnostics and exit codes. The executable and C++ tests share the same CLI
implementation. Its headers stay private to the project and the installed SDK
contains only the language runtime.

## Where to make a change

| Directory | Responsibility |
| --- | --- |
| [routing](routing/CommandRegistry.cpp) | Command names, aliases, help entries, operand counts and the default file command |
| [commands](../../include/cli/commands/Builtins.hpp) | Handlers for execution, inspection, help, the REPL and compilation |
| [source](source/SourceReader.cpp) | File and standard input reading, local imports and path checks |
| [repl](repl/ReplSession.cpp) | Interpreter state, history, evaluation and reset between submissions |
| [output](output/) | Values, diagnostics, syntax trees, tokens and execution traces |
| [compilation](compilation/Compiler.cpp) | Bundle sources, find the SDK, write the launcher, call Clang and publish the executable |
| [platform](platform/Process.cpp) | Locate the running executable and start the compiler on Windows and POSIX |

For example, [`compile`](commands/Compile.cpp) validates options in
[`CompileArguments.cpp`](commands/CompileArguments.cpp) before loading a file.
The compiler receives `CompileOptions` and works independently of CLI syntax.
Clang links a launcher to the runtime, which interprets the bundled Qilarium
sources when the executable starts.

## Add a command

1. Declare the handler in [`commands/Builtins.hpp`](../../include/cli/commands/Builtins.hpp) and
   implement it beside related handlers. Both build systems discover new
   `.cpp` files in this directory tree.
2. Select a signature from [`routing/Command.hpp`](../../include/cli/routing/Command.hpp).
   All handlers receive a `Context`. Use a second `std::string_view` parameter
   for one operand or `Arguments` for custom option parsing.
3. Add one entry to [`catalog`](routing/CommandRegistry.cpp). Dispatch and
   help use the same list. Commands with custom options handle their own
   `--` separator and throw `UsageError` on invalid arguments.
4. Use the context's streams for input, output and diagnostics. Add a test
   under [`tests/cli`](../../../tests/cli/) and run the
   [CLI checks](../../../tests/README.md#testing-the-cli).

Exit codes are `0` for success, `1` for input, language or build failures,
`2` for invalid command usage and `3` for an incomplete static check.
