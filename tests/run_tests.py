"""
Runs a HackerRank problem's morfo-based solution(s) against test cases.

Usage:
    python3 run_tests.py <path-to-problem-folder> [language ...]

<path-to-problem-folder> is a directory containing one or more solution
files (any filename) in any of the 10 morfo languages, e.g.:

    ~/Desktop/git/programming-problems/.../compare the triplets/
    ├── solution.py
    ├── CompareTriplets.java
    └── test cases/
        ├── input00.txt
        ├── output00.txt
        └── ...

Every file with a recognized extension (.cpp, .c, .cs, .java, .go, .rs,
.js, .ts, .py, .rb) directly inside that folder is treated as a solution
and run against every test case, feeding it input{NN}.txt (HackerRank's
own download naming — also accepts t{n}_in.txt) on stdin and diffing
stdout (stripped) against the matching output{NN}.txt/t{n}_out.txt. Pass
one or more language names as extra arguments to only run those (e.g.
"python", "rust").

Test cases are looked up as <path>/test cases/, or if that doesn't
exist, <parent of path>/test cases/.

The solution files themselves are never copied or modified — each
language's build/run step references morfo's library out-of-tree (via
PYTHONPATH, -I, classpath, a generated project file with absolute paths,
or `morfo` installed as an npm-linked local package for JS/TS). See
README.md for details and per-language notes.
"""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

MORFO_ROOT = Path(__file__).resolve().parent.parent
TESTS_DIR = MORFO_ROOT / "tests"
CACHE_DIR = TESTS_DIR / ".cache"
TIMEOUT_SECONDS = 10


def require_tool(name: str) -> str:
    """Resolves `name` to an absolute path via Python's own PATH search."""
    path = shutil.which(name)
    if not path:
        raise RuntimeError(f"'{name}' not found on PATH")
    return path


def require_first_tool(*names: str) -> str:
    """Resolves the first of `names` that exists on PATH.

    Used where a tool is versioned in the package name (clang++-23) but
    may also be installed unsuffixed, so neither spelling can be assumed.
    """
    for name in names:
        path = shutil.which(name)
        if path:
            return path
    raise RuntimeError(f"none of {', '.join(names)} found on PATH")


def find_c_compiler() -> str:
    """Resolves a C compiler that supports C23 and VLAs.

    Both clang and gcc qualify; MSVC never did, which is why the C port
    is built with neither on Windows either (cl.exe has no VLA support in
    any mode, and real C code here — including MorfoClient.c — uses them).
    """
    return require_first_tool("clang-23", "clang-22", "clang", "gcc")


def find_cxx_compiler() -> str:
    """Resolves a C++ compiler able to build the morfo modules.

    GCC 16 first, then Clang. Both build this port (see
    cplusplus/README.md), and the order is what decides which standard
    library the solutions get: libstdc++ has the C++23 range adaptors
    libc++ still lacks — `views::stride`, `views::slide`,
    `views::enumerate` and `ranges::fold_left_first` are all absent from
    libc++ 22 — and solutions here use them.

    GCC 15 is deliberately not in the list: it hits the
    closure-across-a-module-boundary bug the README documents
    ("redeclaring 'struct morfo::detail::readln_proxy...'"), which fires
    on any solution reaching the `readln`/`read_n` proxies.
    """
    return require_first_tool("g++-16", "clang++-23", "clang++-22", "clang++")


def is_clang(compiler: str) -> bool:
    """Whether `compiler` is Clang, which decides if the libc++ flags
    below apply — they are Clang-only spellings that GCC rejects."""
    return "clang" in Path(compiler).name


def to_toml_path(path: Path) -> str:
    """Forward-slash form of an absolute path, safe to embed in a TOML
    basic string (backslashes there are escape sequences)."""
    return str(path).replace("\\", "/")


# CMake treats backslashes as escapes in quoted arguments too, so generated
# CMakeLists need the same normalization TOML does.
to_cmake_path = to_toml_path


@dataclass
class TestCase:
    number: int
    input_path: Path
    expected_output_path: Path


@dataclass
class Runner:
    """A prepared, runnable program: run(stdin_bytes) -> (stdout, stderr, returncode)."""

    run: Callable[[bytes], tuple[bytes, bytes, int]]


def run_process(args: list[str], cwd: Path, stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
    proc = subprocess.run(
        args,
        cwd=cwd,
        input=stdin_bytes,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=TIMEOUT_SECONDS,
    )
    return proc.stdout, proc.stderr, proc.returncode


def run_build(args: list[str], cwd: Path) -> subprocess.CompletedProcess:
    """Runs a build command (no stdin needed) with stdin closed, so a tool
    that unexpectedly tries to read from it fails fast instead of hanging
    on an inherited, blocking stdin handle."""
    return subprocess.run(
        args,
        cwd=cwd,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


def ensure_local_package_json(folder: Path) -> None:
    """Creates a minimal package.json in `folder` if one isn't already
    there. Required before `npm link`: without a package.json, npm walks
    up the directory tree looking for one and can end up installing into
    an unrelated ancestor project instead of `folder`."""
    pkg = folder / "package.json"
    if not pkg.exists():
        pkg.write_text('{\n  "private": true,\n  "type": "module"\n}\n', encoding="utf-8")


# --- C++ ---------------------------------------------------------------------

CPP_CMAKELISTS_TEMPLATE = """cmake_minimum_required(VERSION 3.28)

include("{import_std_cmake}")

project(morfo-test-runner CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

add_subdirectory("{morfo_library_dir}" morfo-library)

add_executable(test "{source}")
target_link_libraries(test PRIVATE morfo)
"""


def configure_and_build_cmake(cache: Path, cmakelists: str) -> Path:
    """Writes `cmakelists` into `cache`, configures and builds it, and
    returns the resulting `test` executable.

    Ninja is not optional: of the generators CMake supports, only Ninja
    (and MSBuild, on Windows) implement the C++20 module dependency
    scanning these solutions need.
    """
    cache.mkdir(parents=True, exist_ok=True)
    (cache / "CMakeLists.txt").write_text(cmakelists, encoding="utf-8")

    build_dir = cache / "build"
    compiler = find_cxx_compiler()

    # CMake refuses to reconfigure an existing build tree with a different
    # compiler ("CXX compiler has changed"), so a toolchain switch means
    # starting that tree over rather than reusing its cache.
    cached_compiler = ""
    cmake_cache = build_dir / "CMakeCache.txt"
    if cmake_cache.exists():
        for line in cmake_cache.read_text(encoding="utf-8").splitlines():
            if line.startswith("CMAKE_CXX_COMPILER:"):
                cached_compiler = line.partition("=")[2]
                break
    if cached_compiler and cached_compiler != compiler:
        shutil.rmtree(build_dir, ignore_errors=True)

    # The flags have to be in effect while CMake probes the toolchain
    # during project(), which is why they are configure-time cache
    # variables rather than add_compile_options — see cplusplus/README.md.
    if is_clang(compiler):
        # -stdlib= is a Clang spelling; libstdc++ is GCC's default anyway.
        toolchain_flags = [
            "-DCMAKE_CXX_FLAGS=-stdlib=libc++",
            "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++",
        ]
    else:
        # GCC needs -O2 to stay inside TIMEOUT_SECONDS: unoptimized, the
        # O(n^2) solutions run ~1.5x slower than the Clang build and blow
        # the 10s budget (acm icpc team took 14s at -O0).
        #
        # _GLIBCXX_ASSERTIONS is then explicit because it is what Ubuntu's
        # GCC turns on only at -O0, and optimizing would otherwise drop the
        # library precondition checks — the checks that catch a `std::lcm`
        # overflow or an `iota(value, bound)` with bound < value instead of
        # letting either wrap silently.
        toolchain_flags = ["-DCMAKE_CXX_FLAGS=-O2 -D_GLIBCXX_ASSERTIONS"]

    result = run_build(
        [
            require_tool("cmake"), "-S", str(cache), "-B", str(build_dir),
            "-G", "Ninja",
            f"-DCMAKE_CXX_COMPILER={compiler}",
            *toolchain_flags,
            "-DCMAKE_BUILD_TYPE=Debug",
            "-Wno-dev",
        ],
        cache,
    )
    if result.returncode != 0:
        raise RuntimeError(f"C++ configure failed:\n{result.stdout}\n{result.stderr}")

    result = run_build([require_tool("cmake"), "--build", str(build_dir)], cache)
    if result.returncode != 0:
        raise RuntimeError(f"C++ build failed:\n{result.stdout}\n{result.stderr}")

    exe = build_dir / "test"
    if not exe.exists():
        raise RuntimeError(f"C++ build succeeded but {exe} was not produced")
    return exe


def prepare_cpp(source: Path) -> Runner:
    """Builds the solution against the real morfo module library.

    add_subdirectory() on cplusplus/MorfoLibrary is what keeps this
    out-of-tree: the library is compiled from its own sources in place,
    and nothing is copied into the solution's folder or vice versa.
    """
    cache = CACHE_DIR / "cpp"
    exe = configure_and_build_cmake(
        cache,
        CPP_CMAKELISTS_TEMPLATE.format(
            import_std_cmake=to_cmake_path(MORFO_ROOT / "cplusplus" / "cmake" / "ImportStd.cmake"),
            morfo_library_dir=to_cmake_path(MORFO_ROOT / "cplusplus" / "MorfoLibrary"),
            source=to_cmake_path(source),
        ),
    )

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([str(exe)], cache, stdin_bytes)

    return Runner(run)


def prepare_c(source: Path) -> Runner:
    """Compiles the solution together with the library's own .c files.

    Simpler than the C++ path — no modules to scan, so there is nothing
    CMake would buy us here over invoking the compiler directly.
    """
    cc = find_c_compiler()
    cache = CACHE_DIR / "c"
    cache.mkdir(parents=True, exist_ok=True)

    include_dir = MORFO_ROOT / "c" / "MorfoLibrary" / "include"
    src_dir = MORFO_ROOT / "c" / "MorfoLibrary" / "src"
    exe = cache / "test_c"

    # Globbed rather than listed: a hardcoded list silently links fine and
    # then fails on the first solution to call whatever was left out.
    library_sources = sorted(str(path) for path in src_dir.glob("*.c"))

    result = run_build(
        [
            cc, "-std=c23", "-I", str(include_dir),
            "-o", str(exe), str(source),
            *library_sources,
            "-lm",
        ],
        cache,
    )
    if result.returncode != 0 or not exe.exists():
        raise RuntimeError(f"C build failed:\n{result.stdout}\n{result.stderr}")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([str(exe)], cache, stdin_bytes)

    return Runner(run)


# --- C# -----------------------------------------------------------------

CSHARP_CSPROJ_TEMPLATE = """<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net10.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>
    <AssemblyName>MorfoTestRunnerCSharp</AssemblyName>
  </PropertyGroup>
  <ItemGroup>
    <Compile Include="{source}" />
  </ItemGroup>
  <ItemGroup>
    <ProjectReference Include="{library_csproj}" />
    <ProjectReference Include="{collections_csproj}" />
    <ProjectReference Include="{math_csproj}" />
  </ItemGroup>
</Project>
"""


def prepare_csharp(source: Path) -> Runner:
    dotnet = require_tool("dotnet")
    cache = CACHE_DIR / "csharp"
    cache.mkdir(parents=True, exist_ok=True)

    csproj = cache / "TestRunner.csproj"
    csproj.write_text(
        CSHARP_CSPROJ_TEMPLATE.format(
            source=str(source),
            library_csproj=str(MORFO_ROOT / "csharp" / "Morfo.IO" / "Morfo.IO.csproj"),
            collections_csproj=str(
                MORFO_ROOT / "csharp" / "Morfo.Collections" / "Morfo.Collections.csproj"
            ),
            math_csproj=str(MORFO_ROOT / "csharp" / "Morfo.Math" / "Morfo.Math.csproj"),
        ),
        encoding="utf-8",
    )

    result = run_build(
        [dotnet, "build", str(csproj), "-c", "Release", "-v", "quiet", "--nologo"],
        cache,
    )
    if result.returncode != 0:
        raise RuntimeError(f"C# build failed:\n{result.stdout}\n{result.stderr}")

    dll_candidates = list((cache / "bin" / "Release").rglob("MorfoTestRunnerCSharp.dll"))
    if not dll_candidates:
        raise RuntimeError("C# build succeeded but MorfoTestRunnerCSharp.dll was not found")
    dll = dll_candidates[0]

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([dotnet, str(dll)], cache, stdin_bytes)

    return Runner(run)


# --- Java -----------------------------------------------------------------

def find_java25() -> str:
    """Resolves a JDK 25 `java` executable.

    The morfo Java library targets Java 25 (see java/lib/build.gradle.kts)
    and solutions use JEP 512's compact source files / instance main
    methods, finalized in JDK 25. The *run* step below invokes `java`
    directly, so it looks for a JDK 25 first rather than trusting PATH,
    which may point at an older JDK that cannot parse this syntax at all.
    A newer one on PATH works as well.

    Checks the JetBrains-managed location first (~/.jdks), then the usual
    distro location (/usr/lib/jvm), then falls back to PATH.
    """
    for root in (Path.home() / ".jdks", Path("/usr/lib/jvm")):
        if not root.is_dir():
            continue
        candidates = sorted(root.glob("*25*/bin/java"), reverse=True)
        if candidates:
            return str(candidates[0])
    return require_tool("java")


def find_gradle(java_dir: Path) -> str:
    """Resolves a Gradle launcher, preferring the wrapper the repo ships.

    `java/gradlew` pins the Gradle version the build was written against
    and needs nothing installed, so it is the only launcher guaranteed to
    match. A system `gradle` is the fallback for a checkout where the
    wrapper is missing or not executable.
    """
    wrapper = java_dir / "gradlew"
    if os.access(wrapper, os.X_OK):
        return str(wrapper)
    return require_tool("gradle")


def prepare_java(source: Path) -> Runner:
    java_dir = MORFO_ROOT / "java"
    gradle = find_gradle(java_dir)
    java = find_java25()

    result = run_build([gradle, ":lib:build", "-q"], java_dir)
    if result.returncode != 0:
        raise RuntimeError(f"Java library build failed:\n{result.stdout}\n{result.stderr}")

    jar_candidates = list((java_dir / "lib" / "build" / "libs").glob("*.jar"))
    if not jar_candidates:
        raise RuntimeError("Java library build succeeded but no jar was found")
    jar = jar_candidates[0]

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        # Uses the JEP 330 single-file source launcher (`java <file>.java`):
        # compiles and runs in one step, and — unlike a normal `public
        # class Foo` file — doesn't require the class name to match the
        # filename, since these solution files can be named anything.
        return run_process([java, "-cp", str(jar), str(source)], source.parent, stdin_bytes)

    return Runner(run)


# --- Go -----------------------------------------------------------------

GO_MOD_TEMPLATE = """module morfotestrunner

go 1.27

require morfo v0.0.0

replace morfo => {morfo_go_dir}
"""


def find_go() -> str:
    """Resolves a `go` executable.

    Prefers PATH, but also checks `~/sdk/<version>/bin/go`, where GoLand
    puts the SDKs it downloads and manages itself — that is the only copy
    present on some machines.
    """
    on_path = shutil.which("go")
    if on_path:
        return on_path

    sdk_dir = Path.home() / "sdk"
    if sdk_dir.is_dir():
        candidates = sorted(sdk_dir.glob("go*/bin/go"), reverse=True)
        if candidates:
            return str(candidates[0])
    raise RuntimeError("'go' not found on PATH or under ~/sdk")


def prepare_go(source: Path) -> Runner:
    go = find_go()
    cache = CACHE_DIR / "go"
    cache.mkdir(parents=True, exist_ok=True)

    (cache / "go.mod").write_text(
        GO_MOD_TEMPLATE.format(morfo_go_dir=str(MORFO_ROOT / "go")),
        encoding="utf-8",
    )

    exe = cache / "test_go"
    result = run_build([go, "build", "-o", str(exe), str(source)], cache)
    if result.returncode != 0 or not exe.exists():
        raise RuntimeError(f"Go build failed:\n{result.stdout}\n{result.stderr}")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([str(exe)], cache, stdin_bytes)

    return Runner(run)


# --- Rust -----------------------------------------------------------------

RUST_CARGO_TOML_TEMPLATE = """[package]
name = "morfo-test-runner"
version = "0.1.0"
edition = "2024"
publish = false

[dependencies]
morfo = {{ path = "{morfo_rust_dir}" }}
counter = "0.7"
text_io = "0.1"
num = "0.4"
chrono = "0.4"

[[bin]]
name = "test"
path = "{source}"
"""


def prepare_rust(source: Path) -> Runner:
    cargo = require_tool("cargo")
    cache = CACHE_DIR / "rust"
    cache.mkdir(parents=True, exist_ok=True)

    (cache / "Cargo.toml").write_text(
        RUST_CARGO_TOML_TEMPLATE.format(
            morfo_rust_dir=to_toml_path(MORFO_ROOT / "rust"),
            source=to_toml_path(source),
        ),
        encoding="utf-8",
    )

    result = run_build([cargo, "build", "--quiet", "--bin", "test"], cache)
    if result.returncode != 0:
        raise RuntimeError(f"Rust build failed:\n{result.stdout}\n{result.stderr}")

    exe = cache / "target" / "debug" / "test"
    if not exe.exists():
        raise RuntimeError(f"Rust build succeeded but {exe} was not produced")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([str(exe)], cache, stdin_bytes)

    return Runner(run)


# --- JavaScript -----------------------------------------------------------

def prepare_javascript(source: Path) -> Runner:
    node = require_tool("node")
    npm = require_tool("npm")
    folder = source.parent

    ensure_local_package_json(folder)
    result = run_build([npm, "link", str(MORFO_ROOT / "javascript")], folder)
    if result.returncode != 0:
        raise RuntimeError(f"npm link (JavaScript) failed:\n{result.stdout}\n{result.stderr}")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([node, str(source)], folder, stdin_bytes)

    return Runner(run)


# --- TypeScript -----------------------------------------------------------

def prepare_typescript(source: Path) -> Runner:
    node = require_tool("node")
    npm = require_tool("npm")
    folder = source.parent
    ts_dir = MORFO_ROOT / "typescript"
    tsc = ts_dir / "node_modules" / "typescript" / "bin" / "tsc"
    if not tsc.exists():
        raise RuntimeError(f"TypeScript compiler not found at {tsc} (run `npm install` in typescript/)")

    ensure_local_package_json(folder)
    result = run_build([npm, "link", str(ts_dir)], folder)
    if result.returncode != 0:
        raise RuntimeError(f"npm link (TypeScript) failed:\n{result.stdout}\n{result.stderr}")

    # Compiled output has to live *under* `folder` (not morfo/tests/.cache/):
    # Node's ESM resolver looks for node_modules by walking up from the
    # file being run, not from the process's cwd, so the compiled .js
    # only sees the node_modules/morfo link created above if it's a
    # descendant of the folder that link was created in.
    out_dir = folder / ".morfo_ts_build"
    out_dir.mkdir(exist_ok=True)

    result = run_build(
        [
            node, str(tsc),
            "--module", "NodeNext",
            "--moduleResolution", "NodeNext",
            "--target", "ES2025",
            "--outDir", str(out_dir),
            "--types", "node",
            "--typeRoots", str(ts_dir / "node_modules" / "@types"),
            str(source),
        ],
        folder,
    )
    if result.returncode != 0:
        raise RuntimeError(f"TypeScript build failed:\n{result.stdout}\n{result.stderr}")

    js = out_dir / (source.stem + ".js")
    if not js.exists():
        raise RuntimeError(f"TypeScript build succeeded but {js} was not produced")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([node, str(js)], folder, stdin_bytes)

    return Runner(run)


# --- Python -----------------------------------------------------------------

def prepare_python(source: Path) -> Runner:
    python_exe = MORFO_ROOT / "python" / ".venv" / "bin" / "python"
    if not python_exe.exists():
        python_exe = Path(sys.executable)

    morfo_python_dir = str(MORFO_ROOT / "python")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        proc = subprocess.run(
            [str(python_exe), str(source)],
            cwd=source.parent,
            input=stdin_bytes,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=TIMEOUT_SECONDS,
            env={**os.environ, "PYTHONPATH": morfo_python_dir},
        )
        return proc.stdout, proc.stderr, proc.returncode

    return Runner(run)


# --- Ruby -----------------------------------------------------------------

def prepare_ruby(source: Path) -> Runner:
    ruby = require_tool("ruby")
    ruby_lib = str(MORFO_ROOT / "ruby" / "lib")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return run_process([ruby, f"-I{ruby_lib}", str(source)], source.parent, stdin_bytes)

    return Runner(run)


@dataclass
class Language:
    name: str
    extensions: tuple[str, ...]
    prepare: Callable[[Path], Runner]


LANGUAGES = [
    Language("C++", (".cpp",), prepare_cpp),
    Language("C", (".c",), prepare_c),
    Language("C#", (".cs",), prepare_csharp),
    Language("Java", (".java",), prepare_java),
    Language("Go", (".go",), prepare_go),
    Language("Rust", (".rs",), prepare_rust),
    Language("JavaScript", (".js",), prepare_javascript),
    Language("TypeScript", (".ts",), prepare_typescript),
    Language("Python", (".py",), prepare_python),
    Language("Ruby", (".rb",), prepare_ruby),
]


def find_solutions(problem_dir: Path) -> list[tuple[Language, Path]]:
    found = []
    for entry in sorted(problem_dir.iterdir()):
        if not entry.is_file():
            continue
        for lang in LANGUAGES:
            if entry.suffix in lang.extensions:
                found.append((lang, entry))
                break
    return found


def find_cases_dir(problem_dir: Path) -> Path:
    direct = problem_dir / "test cases"
    if direct.is_dir():
        return direct

    parent_cases = problem_dir.parent / "test cases"
    if parent_cases.is_dir():
        return parent_cases

    raise RuntimeError(
        f"No 'test cases' folder found in {problem_dir} or {problem_dir.parent}"
    )


def discover_test_cases(cases_dir: Path) -> list[TestCase]:
    """Recognizes two naming conventions: `t{n}_in.txt`/`t{n}_out.txt`
    (this tool's own convention) and `input{NN}.txt`/`output{NN}.txt`
    (HackerRank's actual download naming — what every real problem folder
    in this repo uses)."""
    cases = []
    seen_numbers = set()

    for in_path in cases_dir.glob("t*_in.txt"):
        m = re.fullmatch(r"t(\d+)_in\.txt", in_path.name)
        if not m:
            continue
        n = int(m.group(1))
        out_path = cases_dir / f"t{n}_out.txt"
        if not out_path.exists():
            print(f"warning: {in_path.name} has no matching t{n}_out.txt, skipping")
            continue
        cases.append(TestCase(n, in_path, out_path))
        seen_numbers.add(n)

    for in_path in cases_dir.glob("input*.txt"):
        m = re.fullmatch(r"input(\d+)\.txt", in_path.name)
        if not m:
            continue
        digits = m.group(1)
        n = int(digits)
        if n in seen_numbers:
            continue
        out_path = cases_dir / f"output{digits}.txt"
        if not out_path.exists():
            print(f"warning: {in_path.name} has no matching output{digits}.txt, skipping")
            continue
        cases.append(TestCase(n, in_path, out_path))
        seen_numbers.add(n)

    return sorted(cases, key=lambda c: c.number)


def normalize(text: bytes) -> str:
    return text.decode("utf-8", errors="replace").replace("\r\n", "\n").strip()


def main() -> None:
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)

    problem_dir = Path(sys.argv[1]).resolve()
    requested = {arg.lower() for arg in sys.argv[2:]}

    if not problem_dir.is_dir():
        print(f"Error: {problem_dir} is not a directory")
        sys.exit(1)

    try:
        cases_dir = find_cases_dir(problem_dir)
    except RuntimeError as e:
        print(f"Error: {e}")
        sys.exit(1)

    cases = discover_test_cases(cases_dir)
    if not cases:
        print(f"No test cases found in {cases_dir}")
        sys.exit(1)

    solutions = find_solutions(problem_dir)
    if requested:
        solutions = [(lang, path) for lang, path in solutions if lang.name.lower() in requested]

    if not solutions:
        print(f"No recognized solution files found in {problem_dir}")
        sys.exit(1)

    print(f"Problem: {problem_dir}")
    print(f"Test cases: {cases_dir} ({len(cases)} found)\n")

    overall_pass = 0
    overall_total = 0

    for lang, source in solutions:
        print(f"{lang.name} ({source.name}):")
        try:
            runner = lang.prepare(source)
        except RuntimeError as e:
            print(f"  BUILD FAILED: {e}")
            continue
        except (FileNotFoundError, subprocess.SubprocessError) as e:
            print(f"  BUILD FAILED: {e}")
            continue

        for case in cases:
            overall_total += 1
            stdin_bytes = case.input_path.read_bytes()
            expected = normalize(case.expected_output_path.read_bytes())

            try:
                stdout, stderr, returncode = runner.run(stdin_bytes)
            except subprocess.TimeoutExpired:
                print(f"  t{case.number}: TIMEOUT (> {TIMEOUT_SECONDS}s)")
                continue
            except (FileNotFoundError, subprocess.SubprocessError) as e:
                print(f"  t{case.number}: RUN FAILED ({e})")
                continue

            actual = normalize(stdout)

            if returncode != 0:
                print(f"  t{case.number}: FAIL (exit code {returncode})")
                if stderr:
                    print(f"    stderr: {normalize(stderr)[:500]}")
                continue

            if actual == expected:
                print(f"  t{case.number}: pass")
                overall_pass += 1
            else:
                print(f"  t{case.number}: FAIL")
                print(f"    expected: {expected[:200]!r}")
                print(f"    actual:   {actual[:200]!r}")

        print()

    print(f"Summary: {overall_pass}/{overall_total} passed")
    if overall_pass != overall_total:
        sys.exit(1)


if __name__ == "__main__":
    main()
