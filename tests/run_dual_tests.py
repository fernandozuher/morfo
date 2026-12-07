"""
Runs a HackerRank problem's plain solution(s) AND its morfo-based
solution(s) against the same test cases, side by side.

Usage:
    python3 run_dual_tests.py <path-to-problem-folder> [language ...]

Expects this exact layout (as produced by hand-porting a plain solution
to morfo, one language at a time):

    <problem-folder>/
    ├── plus_minus.py                  (plain solution, no morfo)
    ├── plus_minus.cpp
    ├── ... (one file per language, any filename, recognized by extension)
    ├── with morfo library/
    │   ├── plus_minus.py              (same problem, using morfo)
    │   ├── plus_minus.cpp
    │   └── ...
    └── test cases/
        ├── input00.txt
        ├── output00.txt
        └── ...                       (also accepts t{n}_in.txt/t{n}_out.txt)

Solution files are never copied or modified. This reuses run_tests.py's
out-of-tree build machinery for the morfo variant (see its README), and
mirrors it with morfo-free equivalents for the plain variant, so a plain
solution is built/run with no morfo dependency at all — except Rust, whose
plain HackerRank solutions in this repo use `text_io::read!()`, which
still needs to be declared as a Cargo dependency to build.

Pass one or more language names as extra arguments to only run those.
"""

from __future__ import annotations

import re
import sys
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

sys.path.insert(0, str(Path(__file__).resolve().parent))
import run_tests as rt  # noqa: E402

MORFO_ROOT = rt.MORFO_ROOT
CACHE_DIR = rt.CACHE_DIR
TIMEOUT_SECONDS = rt.TIMEOUT_SECONDS


@dataclass
class PlainLanguage:
    name: str
    extensions: tuple[str, ...]
    prepare: Callable[[Path], "rt.Runner"]


# --- plain (morfo-free) build steps -----------------------------------------

PLAIN_CPP_CMAKELISTS_TEMPLATE = """cmake_minimum_required(VERSION 3.28)

include("{import_std_cmake}")

project(morfo-plain-test-runner CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

add_executable(test "{source}")
"""


def prepare_plain_cpp(source: Path) -> "rt.Runner":
    """Same CMake machinery as the morfo variant, minus the library.

    The plain solutions still use `import std;`, so they need the std
    module setup even though they import no morfo — which is why this
    reuses ImportStd.cmake rather than just calling the compiler.
    """
    cache = CACHE_DIR / "plain_cpp"
    exe = rt.configure_and_build_cmake(
        cache,
        PLAIN_CPP_CMAKELISTS_TEMPLATE.format(
            import_std_cmake=rt.to_cmake_path(MORFO_ROOT / "cplusplus" / "cmake" / "ImportStd.cmake"),
            source=rt.to_cmake_path(source),
        ),
    )

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([str(exe)], cache, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_c(source: Path) -> "rt.Runner":
    cc = rt.find_c_compiler()
    cache = CACHE_DIR / "plain_c"
    cache.mkdir(parents=True, exist_ok=True)

    exe = cache / "test_plain_c"

    result = rt.run_build([cc, "-std=c23", "-o", str(exe), str(source)], cache)
    if result.returncode != 0 or not exe.exists():
        raise RuntimeError(f"C build failed:\n{result.stdout}\n{result.stderr}")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([str(exe)], cache, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_csharp(source: Path) -> "rt.Runner":
    dotnet = rt.require_tool("dotnet")
    cache = CACHE_DIR / "plain_csharp"
    cache.mkdir(parents=True, exist_ok=True)

    template = """<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net10.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>
    <AssemblyName>MorfoTestRunnerPlainCSharp</AssemblyName>
  </PropertyGroup>
  <ItemGroup>
    <Compile Include="{source}" />
  </ItemGroup>
</Project>
"""
    csproj = cache / "PlainTestRunner.csproj"
    csproj.write_text(template.format(source=str(source)), encoding="utf-8")

    result = rt.run_build(
        [dotnet, "build", str(csproj), "-c", "Release", "-v", "quiet", "--nologo"],
        cache,
    )
    if result.returncode != 0:
        raise RuntimeError(f"C# build failed:\n{result.stdout}\n{result.stderr}")

    dll_candidates = list((cache / "bin" / "Release").rglob("MorfoTestRunnerPlainCSharp.dll"))
    if not dll_candidates:
        raise RuntimeError("C# build succeeded but MorfoTestRunnerPlainCSharp.dll was not found")
    dll = dll_candidates[0]

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([dotnet, str(dll)], cache, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_java(source: Path) -> "rt.Runner":
    java = rt.find_java25()

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([java, str(source)], source.parent, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_go(source: Path) -> "rt.Runner":
    go = rt.find_go()
    cache = CACHE_DIR / "plain_go"
    cache.mkdir(parents=True, exist_ok=True)

    (cache / "go.mod").write_text("module morfoplaintestrunner\n\ngo 1.22.2\n", encoding="utf-8")

    exe = cache / "test_plain_go"
    result = rt.run_build([go, "build", "-o", str(exe), str(source)], cache)
    if result.returncode != 0 or not exe.exists():
        raise RuntimeError(f"Go build failed:\n{result.stdout}\n{result.stderr}")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([str(exe)], cache, stdin_bytes)

    return rt.Runner(run)


PLAIN_RUST_CARGO_TOML_TEMPLATE = """[package]
name = "morfo-plain-test-runner"
version = "0.1.0"
edition = "2024"
publish = false

[dependencies]
text_io = "0.1"

[[bin]]
name = "test"
path = "{source}"
"""


def prepare_plain_rust(source: Path) -> "rt.Runner":
    cargo = rt.require_tool("cargo")
    cache = CACHE_DIR / "plain_rust"
    cache.mkdir(parents=True, exist_ok=True)

    (cache / "Cargo.toml").write_text(
        PLAIN_RUST_CARGO_TOML_TEMPLATE.format(source=rt.to_toml_path(source)),
        encoding="utf-8",
    )

    result = rt.run_build([cargo, "build", "--quiet", "--bin", "test"], cache)
    if result.returncode != 0:
        raise RuntimeError(f"Rust build failed:\n{result.stdout}\n{result.stderr}")

    exe = cache / "target" / "debug" / "test"
    if not exe.exists():
        raise RuntimeError(f"Rust build succeeded but {exe} was not produced")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([str(exe)], cache, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_javascript(source: Path) -> "rt.Runner":
    node = rt.require_tool("node")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([node, str(source)], source.parent, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_typescript(source: Path) -> "rt.Runner":
    node = rt.require_tool("node")
    ts_dir = MORFO_ROOT / "typescript"
    tsc = ts_dir / "node_modules" / "typescript" / "bin" / "tsc"
    if not tsc.exists():
        raise RuntimeError(f"TypeScript compiler not found at {tsc} (run `npm install` in typescript/)")

    cache = CACHE_DIR / "plain_ts"
    out_dir = cache / source.stem
    out_dir.mkdir(parents=True, exist_ok=True)

    result = rt.run_build(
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
        source.parent,
    )
    if result.returncode != 0:
        raise RuntimeError(f"TypeScript build failed:\n{result.stdout}\n{result.stderr}")

    js = out_dir / (source.stem + ".js")
    if not js.exists():
        raise RuntimeError(f"TypeScript build succeeded but {js} was not produced")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([node, str(js)], source.parent, stdin_bytes)

    return rt.Runner(run)


def prepare_plain_python(source: Path) -> "rt.Runner":
    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        proc = subprocess.run(
            [sys.executable, str(source)],
            cwd=source.parent,
            input=stdin_bytes,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=TIMEOUT_SECONDS,
        )
        return proc.stdout, proc.stderr, proc.returncode

    return rt.Runner(run)


def prepare_plain_ruby(source: Path) -> "rt.Runner":
    ruby = rt.require_tool("ruby")

    def run(stdin_bytes: bytes) -> tuple[bytes, bytes, int]:
        return rt.run_process([ruby, str(source)], source.parent, stdin_bytes)

    return rt.Runner(run)


PLAIN_LANGUAGES = [
    PlainLanguage("C++", (".cpp",), prepare_plain_cpp),
    PlainLanguage("C", (".c",), prepare_plain_c),
    PlainLanguage("C#", (".cs",), prepare_plain_csharp),
    PlainLanguage("Java", (".java",), prepare_plain_java),
    PlainLanguage("Go", (".go",), prepare_plain_go),
    PlainLanguage("Rust", (".rs",), prepare_plain_rust),
    PlainLanguage("JavaScript", (".js",), prepare_plain_javascript),
    PlainLanguage("TypeScript", (".ts",), prepare_plain_typescript),
    PlainLanguage("Python", (".py",), prepare_plain_python),
    PlainLanguage("Ruby", (".rb",), prepare_plain_ruby),
]
PLAIN_BY_NAME = {lang.name: lang for lang in PLAIN_LANGUAGES}


def find_solutions_plain(problem_dir: Path) -> list[tuple[PlainLanguage, Path]]:
    found = []
    for entry in sorted(problem_dir.iterdir()):
        if not entry.is_file():
            continue
        for lang in PLAIN_LANGUAGES:
            if entry.suffix in lang.extensions:
                found.append((lang, entry))
                break
    return found


# --- test case discovery: accepts either naming convention ------------------

def discover_test_cases(cases_dir: Path) -> list["rt.TestCase"]:
    cases: dict[int, rt.TestCase] = {}

    for in_path in cases_dir.glob("input*.txt"):
        m = re.fullmatch(r"input(\d+)\.txt", in_path.name)
        if not m:
            continue
        n = int(m.group(1))
        out_path = cases_dir / f"output{m.group(1)}.txt"
        if out_path.exists():
            cases[n] = rt.TestCase(n, in_path, out_path)
        else:
            print(f"warning: {in_path.name} has no matching output{m.group(1)}.txt, skipping")

    for in_path in cases_dir.glob("t*_in.txt"):
        m = re.fullmatch(r"t(\d+)_in\.txt", in_path.name)
        if not m:
            continue
        n = int(m.group(1))
        if n in cases:
            continue
        out_path = cases_dir / f"t{n}_out.txt"
        if out_path.exists():
            cases[n] = rt.TestCase(n, in_path, out_path)
        else:
            print(f"warning: {in_path.name} has no matching t{n}_out.txt, skipping")

    return [cases[n] for n in sorted(cases)]


def run_variant(label: str, solutions, cases: list["rt.TestCase"], requested: set[str]) -> tuple[int, int, list[str]]:
    if requested:
        solutions = [(lang, path) for lang, path in solutions if lang.name.lower() in requested]

    pass_count = 0
    total_count = 0
    build_failures = []

    print(f"=== {label} ===")
    if not solutions:
        print("  (no recognized solution files found)\n")
        return pass_count, total_count, build_failures

    for lang, source in solutions:
        print(f"{lang.name} ({source.name}):")
        try:
            runner = lang.prepare(source)
        except (RuntimeError, FileNotFoundError, subprocess.SubprocessError) as e:
            print(f"  BUILD FAILED: {e}")
            build_failures.append(lang.name)
            continue

        for case in cases:
            total_count += 1
            stdin_bytes = case.input_path.read_bytes()
            expected = rt.normalize(case.expected_output_path.read_bytes())

            try:
                stdout, stderr, returncode = runner.run(stdin_bytes)
            except subprocess.TimeoutExpired:
                print(f"  case {case.number}: TIMEOUT (> {TIMEOUT_SECONDS}s)")
                continue
            except (FileNotFoundError, subprocess.SubprocessError) as e:
                print(f"  case {case.number}: RUN FAILED ({e})")
                continue

            actual = rt.normalize(stdout)

            if returncode != 0:
                print(f"  case {case.number}: FAIL (exit code {returncode})")
                if stderr:
                    print(f"    stderr: {rt.normalize(stderr)[:500]}")
                continue

            if actual == expected:
                print(f"  case {case.number}: pass")
                pass_count += 1
            else:
                print(f"  case {case.number}: FAIL")
                print(f"    expected: {expected[:200]!r}")
                print(f"    actual:   {actual[:200]!r}")

        print()

    return pass_count, total_count, build_failures


def main() -> None:
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)

    problem_dir = Path(sys.argv[1]).resolve()
    requested = {arg.lower() for arg in sys.argv[2:]}

    if not problem_dir.is_dir():
        print(f"Error: {problem_dir} is not a directory")
        sys.exit(1)

    morfo_dir = problem_dir / "with morfo library"
    if not morfo_dir.is_dir():
        print(f"Error: {morfo_dir} not found")
        sys.exit(1)

    cases_dir = problem_dir / "test cases"
    if not cases_dir.is_dir():
        print(f"Error: {cases_dir} not found")
        sys.exit(1)

    cases = discover_test_cases(cases_dir)
    if not cases:
        print(f"No test cases found in {cases_dir}")
        sys.exit(1)

    print(f"Problem: {problem_dir}")
    print(f"Test cases: {cases_dir} ({len(cases)} found)\n")

    plain_solutions = find_solutions_plain(problem_dir)
    morfo_solutions = rt.find_solutions(morfo_dir)

    plain_pass, plain_total, plain_failed_builds = run_variant("plain (no morfo)", plain_solutions, cases, requested)
    morfo_pass, morfo_total, morfo_failed_builds = run_variant("with morfo library", morfo_solutions, cases, requested)

    print(f"Summary: plain {plain_pass}/{plain_total} passed, morfo {morfo_pass}/{morfo_total} passed")
    if plain_failed_builds:
        print(f"  plain build failures: {', '.join(plain_failed_builds)}")
    if morfo_failed_builds:
        print(f"  morfo build failures: {', '.join(morfo_failed_builds)}")

    if (
        plain_pass != plain_total
        or morfo_pass != morfo_total
        or plain_failed_builds
        or morfo_failed_builds
    ):
        sys.exit(1)


if __name__ == "__main__":
    main()
