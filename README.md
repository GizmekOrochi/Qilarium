<h1>
  <picture>
    <img src="./docs/NovaC_Logo.webp" alt="" width="68" height="68" align="absmiddle">
  </picture>
  NovaC
</h1>

**A programming language you can change while it runs.**

[![Language status: V1 preview](https://img.shields.io/badge/language-V1%20preview-8B46D9)](#build-and-run)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-6252B8)](./src/include/NovaC.hpp)
[![MIT license](https://img.shields.io/badge/license-MIT-377D73)](./LICENSE)

NovaC is a modular C++20 framework for building programming languages. Its own C-like language lets you inspect values, define operators and extend the grammar from inside a program. Each change to the language creates a new revision, so earlier definitions stay accessible.

## Build and run

You'll need Git, GNU Make and a C++20 compiler such as GCC or Clang.

```sh
git clone https://github.com/GizmekOrochi/NovaC.git
cd NovaC
make -j4
./bin/novac repl
```

At the prompt, add a new loop to the grammar and use it on the next line.

```cpp
language.grammar.add("repeat");
repeat 3 times { print("Hello, NovaC!"); }
```

Type `:quit` to exit. Run a file with `./bin/novac main.nc` or run the test suite with `make test`.
