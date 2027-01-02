<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./doc/assets/qilarium-dark.svg">
    <img src="./doc/assets/qilarium.svg" alt="Qilarium" width="224">
  </picture>
</h1>

**A language you can rewrite while it runs.**

Open [the complete offline documentation](doc/site/index.html) after extracting this archive.

**Version 2.2.1** — [release notes](CHANGELOG.md) · [Extensible type guide](doc/types-2.2.1.md) · [examples](examples/) · [validation and limits](doc/release-validation.md).

---

[![linux-gcc](https://github.com/GizmekOrochi/Qilarium/actions/workflows/linux-gcc.yml/badge.svg)](https://github.com/GizmekOrochi/Qilarium/actions/workflows/linux-gcc.yml)
[![linux-clang](https://github.com/GizmekOrochi/Qilarium/actions/workflows/linux-clang.yml/badge.svg)](https://github.com/GizmekOrochi/Qilarium/actions/workflows/linux-clang.yml)
[![macos-clang](https://github.com/GizmekOrochi/Qilarium/actions/workflows/macos-clang.yml/badge.svg)](https://github.com/GizmekOrochi/Qilarium/actions/workflows/macos-clang.yml)
[![win32-msvc](https://github.com/GizmekOrochi/Qilarium/actions/workflows/win32-msvc.yml/badge.svg)](https://github.com/GizmekOrochi/Qilarium/actions/workflows/win32-msvc.yml)

Qilarium is a reflective, self-extensible programming language that can redefine its own syntax, type system, and semantics at runtime while preserving access to previous language revisions.

[![MIT license](https://img.shields.io/badge/license-MIT-377D73)](./LICENSE)

## Build and run

You'll need Git, CMake 3.20+ and a C++20 compiler such as GCC or Clang.

```sh
git clone https://github.com/GizmekOrochi/Qilarium.git
cd Qilarium
cmake -S . -B build
cmake --build build --parallel
./build/bin/qilarium repl
```

On Windows with Visual Studio, build with `cmake --build build --config Release --parallel` and run `build/bin/Release/qilarium.exe`. Git Bash is required for CLI integration tests.

Run the [test suite](tests/README.md) with `ctest --test-dir build -C Release --output-on-failure`.

The [CLI guide](doc/site/index.html#cli) covers commands and exit codes.
The [command registry](src/core/cli/routing/CommandRegistry.cpp) maps names and aliases to their handlers.

## Try the 2.2.1 type system

With GNU Make and a C++20 compiler, run the examples from the project root.

```sh
make -j4 bin/novac
./bin/novac run examples/affine.qlm
./bin/novac run examples/scalars.qlm
./bin/novac run examples/encoding.qlm
```

The [geometry module](examples/math.qlm) installs two- and three-dimensional
point and vector types. The [client](examples/affine.qlm) imports the module
and shows how a change of coordinate width affects new points.

## Build the documentation

Open [the English handbook](doc/site/index.html) directly in a modern browser.
It includes the language reference, executable examples, revision diagrams,
engine and asset guides, C++ integration and an offline public-header browser.

Run `make doc` to assemble `doc/_build/html/index.html` with an up-to-date
header index. The command also includes a generated API when Doxygen is
installed. No Python, package installation, server or network is required.
Use `make -j4 doc-test` to compile the C++ examples and replay the recorded
programs and expected diagnostics. See [the documentation notes](doc/README.md).
