# Qilarium C++ API

<a href="../index.html#embedding">Embedding guide</a> · <a href="../index.html#examples">Example library</a> · <a href="../index.html#api">Handbook reference</a>

## Start a session

Include the umbrella header and construct a facade from the standard definition.
Each call to `interpreter()` starts a fresh program at the facade's current head.

```cpp
   #include <Qilarium.hpp>
   #include <sstream>

   void runExample() {
       qilarium::language::Language language{qilarium::language::standardLanguage()};
       std::ostringstream output;
       auto session = language.interpreter();
       session->setOutput(output);
       qilarium::source::Source source{"example", "example.qlm", "1 + 2;"};
       auto result = session->run(source);
   }
```

The source id identifies a unit across imports. Its display name appears in
diagnostics. The stream is owned by the caller. Declaring it before the
session keeps it alive until after the interpreter releases its binding.

## Choose the scope of a change

Use the same interpreter for successive submissions that share globals.
Use another interpreter when two programs need independent bindings.
Use `Language::fork()` when two hosts need different default revisions.
The new facade shares the version history and copies the branch head.
Activating a revision on a facade affects future sessions. To switch an
existing session, call its own `activate()`.

To add a language feature, supply its descriptor, dependencies and optional
installation callback. Materialization installs engine descriptors in dependency
order, invokes the callbacks, finalizes types and validates syntax. Keep a
prepared-rules handle while using the registries it owns.

## Inspect and execute

An editor can call `inspect()` with a source and prepared rules to examine
syntax without executing the program. A REPL can use `inputState()` to
distinguish an open construct from a complete expression needing a semicolon.

During execution the interpreter prepares the active rules at each unit
boundary. A revision change can therefore affect the following unit. Inspect
the interpreter's tree to see the source ranges and revision transitions.
A module supplied through `addModule()` uses its source id as its key,
falling back to its name. Empty and duplicate keys raise an exception.
