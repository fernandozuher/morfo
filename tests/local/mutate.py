"""
Mutation testing by hand, for the ports whose language has no tool wired in here.

    python3 tests/local/mutate.py [port ...] [--limit N] [--seed S] [--minutes M]

--minutes caps each port's sample: what was tried by then is what is reported.

Takes a copy-on-write copy of the repository, changes one operator at a time in
the riskiest code (search, math and the tokenizers), builds, runs that port's
tests and then its I/O fixtures, and reports what survived. A mutant that does
not compile does not count. A survivor is either a missing test or an equivalent
mutant: read them by hand.

Before the sample each port proves the harness can see a change: the untouched
copy has to pass, and a file with a line of garbage in it has to fail. A build
folder that still points at the original tree fails that second check.

Local only: it takes minutes, and it is not part of tests/run_all.py or CI.
"""

from __future__ import annotations

import argparse
import os
import random
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "tests"))

from run_tests import find_c_compiler, find_cxx_compiler, is_clang  # noqa: E402

TIMEOUT_SECONDS = 180
BUILD = "build/mutate"  # a fresh folder: a build folder copied from the repository still points at the original sources
GARBAGE = "@@@ mutate.py self-check @@@\n"


@dataclass
class Target:
    files: list[str]
    build: list[str] | None
    test: list[str]
    cwd: str
    comment: str = "//"
    io_name: str = ""  # the port's name in tests/run_io.py; empty means the port has no fixtures to run
    io_build: list[str] | None = None  # builds the port's I/O driver, where a build is needed
    setup: list[str] | None = None  # runs once in the copy, before anything else


def configure(compiler_flag: str, compiler: str, extra: list[str]) -> list[str]:
    return ["cmake", "-S", ".", "-B", BUILD, "-G", "Ninja", f"{compiler_flag}={compiler}", "-DCMAKE_BUILD_TYPE=Debug", "-Wno-dev", *extra]


def cmake_extra() -> list[str]:
    return ["-DCMAKE_CXX_FLAGS=-stdlib=libc++", "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++"] if is_clang(find_cxx_compiler()) else []


CMAKE_BUILD = ["cmake", "--build", BUILD]
CTEST = ["ctest", "--test-dir", BUILD, "--stop-on-failure", "--timeout", "60"]

TARGETS = {
    "c": Target(
        ["c/MorfoLibrary/src/lower_bound.c", "c/MorfoLibrary/src/upper_bound.c", "c/MorfoLibrary/src/binary_search.c",
         "c/MorfoLibrary/src/search.c", "c/MorfoLibrary/src/mismatch.c", "c/MorfoLibrary/src/gcd.c", "c/MorfoLibrary/src/lcm.c",
         "c/MorfoLibrary/src/mod_pow.c", "c/MorfoLibrary/src/sum.c", "c/MorfoLibrary/src/tokenizer.c", "c/MorfoLibrary/src/parse.h"],
        CMAKE_BUILD, CTEST, "c", io_name="c", setup=configure("-DCMAKE_C_COMPILER", find_c_compiler(), [])),
    "cpp": Target(
        ["cplusplus/MorfoLibrary/math/morfo.math-gcd.ixx", "cplusplus/MorfoLibrary/math/morfo.math-lcm.ixx",
         "cplusplus/MorfoLibrary/math/morfo.math-mod_pow.ixx", "cplusplus/MorfoLibrary/math/morfo.math-common.ixx",
         "cplusplus/MorfoLibrary/io/input/file/morfo.io.input.file-common.ixx"],
        CMAKE_BUILD, CTEST, "cplusplus", io_name="cpp", setup=configure("-DCMAKE_CXX_COMPILER", find_cxx_compiler(), cmake_extra())),
    "java": Target(
        ["java/lib/src/main/java/morfo/search/Search.java", "java/lib/src/main/java/morfo/math/Gcd.java", "java/lib/src/main/java/morfo/math/Lcm.java",
         "java/lib/src/main/java/morfo/math/Modular.java", "java/lib/src/main/java/morfo/math/Sum.java", "java/lib/src/main/java/morfo/io/Tokenizer.java"],
        None, ["./gradlew", ":lib:test", "--offline", "--no-daemon", "-q"], "java", io_name="java"),
    "cs": Target(
        ["csharp/Morfo.Search/LowerBound.cs", "csharp/Morfo.Search/UpperBound.cs", "csharp/Morfo.Math/Gcd.cs", "csharp/Morfo.Math/Lcm.cs", "csharp/Morfo.IO/Tokenizer.cs"],
        ["dotnet", "build", "Morfo.Tests", "--nologo", "-v", "quiet"], ["dotnet", "run", "--no-build", "--project", "Morfo.Tests"], "csharp",
        io_name="csharp", io_build=["dotnet", "build", "Morfo.IoDriver", "--nologo", "-v", "quiet"]),
    "go": Target(
        ["go/morfosearch/search.go", "go/morfosearch/mismatch.go", "go/morfomath/gcd.go", "go/morfomath/lcm.go", "go/morfomath/mod_pow.go", "go/morfomath/sum.go",
         "go/morfoio/common.go", "go/morfoio/read.go"],
        ["go", "build", "./..."], ["go", "test", "./..."], "go", io_name="go", io_build=["go", "build", "-o", ".iodriver", "./internal/iodriver"]),
    "rs": Target(
        ["rust/src/gcd.rs", "rust/src/lcm.rs", "rust/src/mod_pow.rs", "rust/src/io/input/file/token.rs", "rust/src/io/input/file/read_ln_iter.rs"],
        ["cargo", "build", "--tests", "--quiet"], ["cargo", "test", "--quiet"], "rust", io_name="rust", io_build=["cargo", "build", "--quiet", "--example", "iodriver"]),
    "js": Target(
        ["javascript/src/lower_bound.js", "javascript/src/upper_bound.js", "javascript/src/binary_search.js", "javascript/src/search.js", "javascript/src/gcd.js",
         "javascript/src/lcm.js", "javascript/src/mod_pow.js", "javascript/src/sum.js", "javascript/src/tokenizer.js"],
        None, ["npm", "test", "--silent"], "javascript", io_name="javascript"),
    "ts": Target(
        ["typescript/src/lower_bound.ts", "typescript/src/upper_bound.ts", "typescript/src/binary_search.ts", "typescript/src/search.ts", "typescript/src/gcd.ts",
         "typescript/src/lcm.ts", "typescript/src/mod_pow.ts", "typescript/src/sum.ts", "typescript/src/tokenizer.ts"],
        None, ["npm", "test", "--silent"], "typescript", io_name="typescript"),
    "py": Target(
        ["python/morfo/binary_search.py", "python/morfo/search.py", "python/morfo/mismatch.py", "python/morfo/nth_element.py", "python/morfo/common.py", "python/morfo/read.py", "python/morfo/readln.py"],
        None, [sys.executable, "-m", "unittest", "discover", "-s", "tests"], "python", "#", io_name="python"),
    "rb": Target(
        ["ruby/lib/morfo/tokenizer.rb", "ruby/lib/morfo/nth_element.rb", "ruby/lib/morfo/trailing_zeros.rb"],
        None, ["ruby", "-Ilib", "-Itest", "-e", 'Dir.glob("test/**/*_test.rb").sort.each { |f| require File.expand_path(f) }'], "ruby", "#", io_name="ruby"),
}

SWAPS = [
    # Spaces on both sides, so that a template's angle brackets and a C++ `auto&&` are left alone.
    (r"(?<=\s)<=(?=\s)", "<"), (r"(?<=\s)>=(?=\s)", ">"), (r"(?<=\s)<(?=\s)", "<="), (r"(?<=\s)>(?=\s)", ">="), (r"==", "!="), (r"!=", "=="),
    (r"(?<=\s)&&(?=\s)", "||"), (r"(?<=\s)\|\|(?=\s)", "&&"), (r" \+ ", " - "), (r" - ", " + "), (r" \* ", " + "), (r" / ", " * "), (r" % ", " * "),
    (r"\btrue\b", "false"), (r"\bfalse\b", "true"), (r"\bTrue\b", "False"), (r"\bFalse\b", "True"),
    (r"\+ 1\b", "+ 2"), (r"- 1\b", "- 2"), (r"= 0\b", "= 1"), (r"\b1\b", "2"),
]


def is_code(line: str, comment: str) -> bool:
    stripped = line.strip()
    return bool(stripped) and not stripped.startswith((comment, "*", "/*", '"""', "#include", "import ", "using ", "//"))


def mutants(path: Path, comment: str):
    found = []
    lines = path.read_text(encoding="utf-8").splitlines(keepends=True)
    in_docstring = False
    for number, line in enumerate(lines):
        if comment == "#" and line.count('"""') % 2 == 1:
            in_docstring = not in_docstring
            continue
        if in_docstring or not is_code(line, comment):
            continue
        code = line.split(comment, 1)[0]
        for pattern, replacement in SWAPS:
            for match in re.finditer(pattern, code):
                found.append((number, match.start(), match.end(), replacement))
    return lines, found


def apply(lines, mutant):
    number, start, end, replacement = mutant
    changed = list(lines)
    line = changed[number]
    changed[number] = line[:start] + replacement + line[end:]
    return "".join(changed), line.strip(), changed[number].strip()


def run(command, cwd):
    # In a session of its own, so that a timeout takes the whole tree: a mutant that loops forever
    # sits in a grandchild (`npm` -> `node --test` -> a worker), which outlives its parent otherwise.
    process = subprocess.Popen(command, cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
    try:
        output, _ = process.communicate(timeout=TIMEOUT_SECONDS)
        return process.returncode, output.decode("utf-8", "replace")
    except subprocess.TimeoutExpired:
        os.killpg(process.pid, signal.SIGKILL)
        process.communicate()
        return 124, "timeout"


def verdict(target: Target, cwd: Path, env_root: Path) -> str:
    """invalid, killed or survived, for the tree as it stands."""
    if target.build and run(target.build, cwd)[0] != 0:
        return "invalid"
    if run(target.test, cwd)[0] != 0:
        return "killed"
    if target.io_name:
        if target.io_build and run(target.io_build, cwd)[0] != 0:
            return "invalid"
        if run([sys.executable, str(env_root / "tests" / "run_io.py"), target.io_name], cwd)[0] != 0:
            return "killed"
    return "survived"


def self_check(target: Target, path: Path, cwd: Path, env_root: Path) -> str | None:
    """Why this port's results could not be trusted, or None."""
    outcome = verdict(target, cwd, env_root)
    if outcome != "survived":
        return f"the untouched copy did not pass ({outcome})"
    original = path.read_text(encoding="utf-8")
    path.write_text(GARBAGE + original, encoding="utf-8")
    outcome = verdict(target, cwd, env_root)
    path.write_text(original, encoding="utf-8")
    if target.build:
        run(target.build, cwd)
    return "a file full of garbage still passed: the build does not use this copy" if outcome == "survived" else None


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("ports", nargs="*")
    parser.add_argument("--limit", type=int, default=40)
    parser.add_argument("--seed", type=int, default=20261109)
    parser.add_argument("--minutes", type=float, default=30.0)
    args = parser.parse_args()
    sys.stdout.reconfigure(line_buffering=True)  # a run can take hours: what it has found shows as it goes
    os.environ["MORFO_IO_BUILD"] = BUILD
    wanted = args.ports or list(TARGETS)
    with tempfile.TemporaryDirectory(prefix="morfo-mutate-") as tmp:
        copy = Path(tmp) / "repo"
        subprocess.run(["cp", "-cR", str(ROOT), str(copy)], check=True)
        shutil.rmtree(copy / ".git", ignore_errors=True)
        for port in wanted:
            target = TARGETS[port]
            rng = random.Random(f"{args.seed}:{port}")  # per port, so that the sample does not depend on who ran before
            cwd = copy / target.cwd
            if target.setup:
                run(target.setup, cwd)
            trouble = self_check(target, copy / target.files[0], cwd, copy)
            if trouble:
                print(f"{port}: not run, {trouble}")
                continue
            pool = []
            for name in target.files:
                path = copy / name
                if not path.exists():
                    print(f"{port}: no such file {name}", file=sys.stderr)
                    continue
                lines, found = mutants(path, target.comment)
                pool += [(path, lines, m) for m in found]
            rng.shuffle(pool)
            killed = invalid = 0
            survivors = []
            sample = pool[: args.limit]
            deadline = time.monotonic() + args.minutes * 60
            tried = 0
            for path, lines, mutant in sample:
                if time.monotonic() > deadline:
                    break
                tried += 1
                text, before, after = apply(lines, mutant)
                original = "".join(lines)
                path.write_text(text, encoding="utf-8")
                outcome = verdict(target, cwd, copy)
                if outcome == "invalid":
                    invalid += 1
                elif outcome == "killed":
                    killed += 1
                else:
                    survivors.append(f"{path.relative_to(copy)}:{mutant[0] + 1}: {before}  ->  {after}")
                path.write_text(original, encoding="utf-8")
            total = tried - invalid
            cut = f", stopped by the clock at {tried} of {len(sample)}" if tried < len(sample) else ""
            print(f"{port}: {killed} of {total} killed ({invalid} did not compile), {len(pool)} possible{cut}")
            for item in survivors:
                print("  survived:", item)
    return 0


if __name__ == "__main__":
    sys.exit(main())
