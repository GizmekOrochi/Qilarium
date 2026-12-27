<p>
  <img src="./docs/NovaC_Logo.webp" alt="NovaC" width="68" align="middle">
  <strong>NovaC</strong>
</p>

**A programming language you can change while it runs.**

---

[![linux-gcc](https://github.com/GizmekOrochi/NovaC/actions/workflows/linux-gcc.yml/badge.svg)](https://github.com/GizmekOrochi/NovaC/actions/workflows/linux-gcc.yml)
[![linux-clang](https://github.com/GizmekOrochi/NovaC/actions/workflows/linux-clang.yml/badge.svg)](https://github.com/GizmekOrochi/NovaC/actions/workflows/linux-clang.yml)
[![macos-clang](https://github.com/GizmekOrochi/NovaC/actions/workflows/macos-clang.yml/badge.svg)](https://github.com/GizmekOrochi/NovaC/actions/workflows/macos-clang.yml)
[![win32-msvc](https://github.com/GizmekOrochi/NovaC/actions/workflows/win32-msvc.yml/badge.svg)](https://github.com/GizmekOrochi/NovaC/actions/workflows/win32-msvc.yml)
[![MIT license](https://img.shields.io/badge/license-MIT-377D73)](./LICENSE)

NovaC is a modular C++20 framework for building programming languages. Its own C-like language lets you inspect values, define operators and extend the grammar from inside a program. Each change to the language creates a new revision, so earlier definitions stay accessible.

[![MIT license](https://img.shields.io/badge/license-MIT-377D73)](./LICENSE)

## Build and run

You'll need Git, CMake 3.20+ and a C++20 compiler such as GCC or Clang.

```sh
git clone https://github.com/GizmekOrochi/NovaC.git
cd NovaC
cmake -S . -B build
cmake --build build --parallel
./build/bin/novac repl
```

At the prompt, add a new loop to the grammar and use it on the next line.

```cpp
language.grammar.add("repeat");
repeat 3 times { print("Hello, NovaC!"); }
```

Type `:quit` to exit. Run a file with `./build/bin/novac main.nc` or run the test suite with `ctest --test-dir build -C Release --output-on-failure`.

On Windows with Visual Studio, build with `cmake --build build --config Release --parallel` and run `build/bin/Release/novac.exe`. Git Bash is required for CLI integration tests.
