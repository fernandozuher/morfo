# morfo test runner

Runs an already-written HackerRank solution (in any of the 10 morfo
languages) against real test case data, without copying the solution
file or modifying it — each language references the morfo library
out-of-tree.

## Usage

```
python3 run_tests.py <path-to-problem-folder> [language ...]
```

`run_dual_tests.py` takes the same arguments and runs a folder's plain
solutions and its `with morfo library/` counterparts side by side against the
same test cases — for checking that adopting morfo did not change a solution's
output.

`<path-to-problem-folder>` is a directory containing one or more solution
files, e.g.:

```
path/to/problems/compare the triplets/
├── solution.py
├── CompareTriplets.java
└── test cases/
    ├── input00.txt
    ├── output00.txt
    ├── input01.txt
    └── output01.txt
```

Every file directly inside that folder with a recognized extension
(`.cpp`, `.c`, `.cs`, `.java`, `.go`, `.rs`, `.js`, `.ts`, `.py`, `.rb`) is
treated as a solution — any filename works, there's no fixed naming
convention. Pass one or more language names as extra arguments to only
run those, e.g. `python3 run_tests.py <path> python rust`.

**Test cases** are looked up as `<path>/test cases/`; if that doesn't
exist, `<parent of path>/test cases/` is tried next (for when several
problems share one test cases folder one level up). Two naming
conventions are recognized: `input{NN}.txt` / `output{NN}.txt` (what
HackerRank's own download produces) and `t{n}_in.txt` / `t{n}_out.txt`.

**Pass/fail**: stdout is compared to the expected output with both sides
`.strip()`-ed and line endings normalized (`\r\n` → `\n`) — the common
"don't fail on trailing whitespace" judging behavior, matching how
HackerRank itself grades.

## How each language finds the morfo library

The solution file's own folder is never touched except where noted.
Nothing is copied — every language references morfo's library by an
out-of-tree mechanism computed from the solution file's absolute path:

| Language   | Mechanism |
|------------|-----------|
| Python     | `PYTHONPATH` environment variable pointing at `morfo/python` |
| Ruby       | `ruby -I<morfo/ruby/lib>` |
| Java       | `java -cp <morfo/java/lib's jar> <file>.java` — JEP 330 single-file source launch (compiles and runs in one step) |
| C          | `clang`/`gcc` invoked directly with `-I <morfo/c/MorfoLibrary/include>` and the library's `.c` files passed alongside yours |
| C++        | A throwaway `CMakeLists.txt` generated into `tests/.cache/cpp/`, with `add_executable` on your file and `add_subdirectory` on `cplusplus/MorfoLibrary` |
| C#         | A throwaway `.csproj` generated into `tests/.cache/csharp/`, same idea with `<ProjectReference>` |
| Rust       | A throwaway `Cargo.toml` generated into `tests/.cache/rust/`, with `morfo = { path = "<absolute morfo/rust>" }` and `[[bin]] path = "<your file>"`, plus the few crates solutions use directly — `num`, `chrono`, `counter`, `text_io` |
| Go         | `go run <your file>`, invoked with cwd set to `tests/.cache/go/`, which holds a generated `go.mod` with `replace morfo => <absolute morfo/go>` — Go resolves the module context from the *current directory*, not the source file's location, so this works regardless of where your file lives |
| JavaScript | `morfo` installed as a real local package via `npm link <absolute morfo/javascript>`, run directly inside **your problem folder** |
| TypeScript | Same `npm link`, plus a compile step; output goes to `<your folder>/.morfo_ts_build/` (see note below) |

Everything under `tests/.cache/` is generated fresh on demand and
gitignored — safe to delete anytime, it'll just rebuild on the next run.

### JS/TS leave two things behind in your problem folder

Unlike every other language, JavaScript and TypeScript **do** add files
next to your solution:

- `package.json` (only if you don't already have one there) and
  `node_modules/morfo` (a symlink to `javascript/` or `typescript/`) —
  required for `npm link`, since without a local `package.json` npm walks
  up the directory tree and can link into an unrelated ancestor project
  instead of your folder.
- TypeScript only: `.morfo_ts_build/` (compiled output) — has to live
  *inside* your folder, not in `tests/.cache/`, because Node's module
  resolution looks for `node_modules` by walking up from the file being
  run, not from the process's working directory.

Both are safe to delete or gitignore in your own solution repo, same as
any project's `node_modules`/build output.

### C++ needs GCC 16 or Clang, CMake and Ninja

The C++ path is the only one with real toolchain requirements, because
morfo's C++ port is built from named modules that `import std;`. It needs
CMake 4.4+, the **Ninja** generator — of CMake's generators only Ninja
(and MSBuild, on Windows) implement C++20 module dependency scanning —
and either **GCC 16+** or **Clang 22+ with libc++**.

`find_cxx_compiler()` prefers **GCC 16**, and that order is deliberate:
it decides which standard library the solutions get, and libc++ 22 is
missing C++23 library features the solutions here use —
`views::stride`, `views::slide`, `views::enumerate` and
`ranges::fold_left_first` are all absent from it but present in
libstdc++. Clang stays as the fallback and still builds every solution
that avoids those four.

GCC **15** is excluded on purpose: it hits the
closure-across-a-module-boundary bug
[`cplusplus/README.md`](../cplusplus/README.md) documents, which fires on
any solution reaching the `readln`/`read_n` proxies.

The GCC build also passes `-O2 -D_GLIBCXX_ASSERTIONS`. `-O2` is needed to
stay inside the 10s timeout — unoptimized, the O(n²) solutions run about
1.5x slower than the Clang build did — and the assertions macro is then
explicit because Ubuntu's GCC only turns it on at `-O0`, so optimizing
would otherwise silently drop the library precondition checks that catch
a `std::lcm` overflow or an `iota(value, bound)` with `bound < value`.

The generated `CMakeLists.txt` includes
[`cplusplus/cmake/ImportStd.cmake`](../cplusplus/cmake/ImportStd.cmake)
rather than repeating its contents, so the experimental-gate UUID and the
libc++ workaround are defined in exactly one place and stay in step with
the library's own build. See
[`cplusplus/README.md`](../cplusplus/README.md) for what those two things
are and why they're needed.

### Java and Go can resolve outside PATH

`find_java25()` checks `~/.jdks` (JetBrains-managed) and `/usr/lib/jvm`
before falling back to PATH, since the Java port needs JDK 25
or newer and PATH's `java` may be older. `find_go()` prefers PATH but
also looks under `~/sdk/<version>/bin/go`, where GoLand puts SDKs it
manages itself.

### Java: no public-class-name constraint

Because these are run via `java <file>.java` (the source-file launcher,
not a traditional `javac` + classname invocation), the file's top-level
class does **not** need to be `public`, and does **not** need to match
the filename — name the file and the class however you like.

## Missing toolchains fail one language, not the run

Each language is prepared independently, so a toolchain that isn't
installed reports `BUILD FAILED: 'cargo' not found on PATH` for that
language and the rest still run. You can also name the languages you want
explicitly:

```
python3 run_tests.py <path> c++ python
```
