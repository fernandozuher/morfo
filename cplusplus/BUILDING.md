# Building the C++ port

Everything in this file is about getting a toolchain that compiles named
modules with `import std;`. For what the library *does*, see
[README.md](README.md).

```bash
cmake --preset clang && cmake --build --preset clang
```

Needs Clang 22+ with **libc++**, CMake 4.4+ and Ninja. The preset names the
compilers `clang` and `clang++`, whichever the `PATH` finds first, and there are
two places where that is not the one wanted:

- **Ubuntu** installs versioned names only, so say which. This is what CI runs,
  for 22 (the floor) and for 23:

  ```bash
  cmake --preset clang -DCMAKE_C_COMPILER=clang-23 -DCMAKE_CXX_COMPILER=clang++-23
  ```

- **Homebrew** keeps LLVM off the `PATH`, where the first `clang++` is Apple's, and
  keeps libc++ in a directory of its own, so the compiler, the std module
  metadata and the link path are all named:

  ```bash
  LLVM=$(brew --prefix llvm)
  cmake --preset clang \
    -DCMAKE_C_COMPILER=$LLVM/bin/clang -DCMAKE_CXX_COMPILER=$LLVM/bin/clang++ \
    -DCMAKE_CXX_STDLIB_MODULES_JSON=$LLVM/lib/c++/libc++.modules.json \
    -DCMAKE_EXE_LINKER_FLAGS="-stdlib=libc++ -L$LLVM/lib/c++ -Wl,-rpath,$LLVM/lib/c++"
  ```

GCC 16 builds it too, against libstdc++:

```bash
cmake --preset gcc && cmake --build --preset gcc
```

## Why Clang, and what happens on GCC

libstdc++ ships std module sources too (`bits/std.cc` plus a
`libstdc++.modules.json`), and CMake consumes them, so `import std;` is not the
obstacle. The obstacle is the compiler. Tested on this port:

| Toolchain | Result |
|---|---|
| Clang 22.1.8 + libc++ 22 | builds |
| Clang 23.1.7 + libc++ 23 (Homebrew) | builds, and passes the suite |
| GCC 15.2.0 + libstdc++ 15 | **fails** — GCC 15 bug, see below |
| GCC 16 trunk (`16-20260322`) + libstdc++ 16 | builds |
| GCC 16.2.0 + libstdc++ 16 | builds, and passes the suite |

GCC 15 rejects the lambda inside `readable_range_container` with
`redeclaring 'struct morfo::detail::readln_proxy@...::<lambda>' in global
module conflicts with import` — a closure-type-across-a-module-boundary bug
that GCC 16 compiles cleanly. GCC 16 is therefore the first GCC that builds
this port. Ubuntu 26.04 has no GCC 16.1 package (its `g++-16` predates the
16.1 release).

The practical consequence is that libc++ is what the `clang` preset, the one
CI runs, builds against, and libc++ lags libstdc++ on some C++23 library
features. Verified absent from libc++ 22 and present in libstdc++ 15/16:
`std::ranges::fold_left_first`, `views::stride`, `views::slide` and
`views::enumerate` — none of them available even behind
`-fexperimental-library`. Code that compiled under MSVC can hit that.

That gap is why [`tests/run_tests.py`](../tests/run_tests.py) makes the
opposite choice and prefers `g++-16`: the companion repo's solutions use
all four, so building them against libc++ does not merely lag, it does
not compile.

Three details are load-bearing and easy to get wrong:

- **`-stdlib=libc++` lives in `CMAKE_CXX_FLAGS`** in
  [CMakePresets.json](CMakePresets.json), not in `add_compile_options`.
  The flag has to be in effect while CMake probes the toolchain, which
  happens during `project()`. Added later, CMake has already probed the
  default standard library and settled `import std;` support against it.
- **`import std;` is still behind an experimental gate in CMake 4.4**, so
  [CMakeLists.txt](CMakeLists.txt) sets `CMAKE_EXPERIMENTAL_CXX_IMPORT_STD`
  before `project()`. That UUID is version-specific — after a CMake upgrade,
  take the new value from `Help/dev/experimental.rst` in that version's
  source tree rather than reusing the old one.
- **Ubuntu's `libc++-22-dev` has a packaging bug.** Its
  `libc++.modules.json` uses relative `source-path`s written for the
  `/usr/lib/llvm-<N>/lib` layout, but the file is installed under the
  multiarch directory where they no longer resolve, so CMake fails at
  generate time looking for `/lib/share/libc++/v1/std.cppm`. CMakeLists.txt
  detects this and points CMake at the `llvm-<N>/lib` copy instead; the
  workaround disables itself once the package is fixed.

CMake is the only build path. The port shipped an MSBuild solution
alongside it until the Visual Studio toolchain was retired; it had drifted
to listing under half the module units by then, which is the failure mode a
second, unbuilt project description invites.

