<p>
  <strong>Qilarium</strong>
</p>

**A programming language you can change while it runs.**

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
