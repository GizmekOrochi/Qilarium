# Qilarium handbook

Open [site/index.html](site/index.html) in a browser. The checked-in handbook
works directly from the file system, including the fonts, diagrams, source
listings, search and public headers. Keep the files in `site/` together.
JavaScript enables navigation and the searchable indexes.

## Reading paths

- **Write a program.** Start with [Quick start](site/index.html#quick), work through
  [A small program](site/index.html#tour), then try [the REPL](site/index.html#repl).
- **Read a rule.** Open [the precedence table](site/index.html#precedence) or
  [the language API](site/index.html#methods). Select a heading to copy its URL.
- **Change the language.** Read [the execution model](site/index.html#units),
  [custom grammar](site/index.html#grammar) and [branch merging](site/index.html#merge).
- **Work on the implementation.** Follow the [architecture map](site/index.html#architecture)
  and inspect the [feature catalog](site/index.html#catalog). Click a feature ID
  to reveal its prerequisites and its immediate dependents.
- **Embed Qilarium.** Build [the first C++ host](site/index.html#embedding) and
  explore [the header reference](site/index.html#api).

Press `/`, `Ctrl+K` or `Cmd+K` to search. Try `Interpreter::run`, `pulse.qlm`
or `precedence`. Use the arrow keys to select a result, Enter to open it and
Escape to close the panel. Each annotated overload has a link. The full header
below those summaries includes inline definitions and other declarations.

## Build locally

Run these commands from the **repository root**. Generating the handbook
requires GNU Make, a POSIX shell and standard utilities including `awk`.
There is no network access, package installation or Python step.

| Command | Result |
| --- | --- |
| `make doc` | Assemble `doc/_build/html/index.html` and refresh example listings, recorded streams and the full header index. |
| `make -j4 doc-test` | Compile the interpreter and C++ hosts, run each case and check the recorded streams, exit status and embedded listings. |
| `make doc-sync` | Build and copy the updated listings and header index back to `doc/site/` for direct offline use. |
| `make doc-clean` | Delete only `doc/_build/`, including generated pages and compiled example hosts. |

If Doxygen is on the path, `make doc` also generates the native class and
member index under `doc/_build/html/api/`. Open it from **C++ API** in the
handbook. Set `DOXYGEN=/path/to/doxygen` to choose another executable.
The built-in header browser works even when Doxygen is absent.

Distribute the whole `doc/_build/html/` directory to include the generated
API. Only the files under `doc/site/`, the example files and the build inputs
belong in version control.

## Reproduce the results

The handbook displays recorded output. Use the local interpreter to run
modified programs. The Makefile builds `bin/novac` and `lib/libNovaC.a`.
The CMake build calls the command-line executable `build/bin/qilarium`.
Both compile the project’s command-line source.

```sh
make -j4 doc-test
cd doc/examples
../../bin/novac run hello.qlm
../../bin/novac trace pulse.qlm
../_build/hosts/host
```

The test runner uses `doc/examples/` as its working directory so module
resolution and diagnostic filenames stay reproducible. A tab-separated row in
`examples/cases.tsv` contains the basename, command and expected exit status.
The commands `run`, `check`, `tokens`, `ast` and `trace` take the matching
`.qlm` file. The `repl` mode sends the listing to standard input. The `cpp`
mode runs a compiled C++20 program. The file `measure.qlm` is a dependency
of `client.qlm` and runs as part of that case.

Each optional `.in` file supplies input. The `.out` and `.err` files capture
standard output and standard error separately. An absent stream is empty.
The comparison includes trailing newlines. Tests cover success, intentional
errors and incomplete static analysis. A fresh process runs each test.

## Maintain the site

1. Edit the relevant `<article>` in `site/index.html`. The comments above each
   article give its section and title. Keep its ID stable for existing links.
   Add a unique ID to each `<h2>` for the on-page navigation.
2. Edit the corresponding source under `examples/`. To add a listing, copy a
   nearby example block and update its ID, file, command, labels and
   `<!-- example name.qlm -->` marker. Register runnable cases in `cases.tsv`.
3. Run the program and inspect its output and errors before updating the
   corresponding fixtures. `make doc` reads the fixtures without executing
   programs. `make doc-test` executes them without rewriting expectations.
4. Run `make doc-sync` after changing fixtures or public headers. The
   `examples.awk` script rebuilds content between the listing markers.
   `headers.awk` reads `src/include/` into `site/headers.js`.
5. Run `make -j4 doc-test`, review the changes and open the built page.

Navigation, search, highlighting and the dependency explorer live in
`site/app.js`. Theme and responsive layout rules live in `site/style.css`.
Inter and JetBrains Mono are bundled with their licenses. `Doxyfile` and
`guide.md` control the additional API view.

This edition was checked with GCC 14.2, CMake 3.31.6 and Doxygen 1.9.8.
The handbook was also built and opened without Doxygen.
