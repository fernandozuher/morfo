"""
Runs the tests of every morfo port, one after the other.

Usage:
    python3 tests/run_all.py [port ...]

With no port named it runs all ten. Ports are named c, cpp, csharp, java, go,
rust, javascript, typescript, python and ruby. Each port's build and test
output is kept in tests/.cache/logs/<port>.log and shown only when it fails.

One port at a time on purpose: the C++ module builds and the JVM between them
are enough to make macOS kill processes for memory if run side by side.
"""

from __future__ import annotations

import shutil
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path

from run_tests import find_c_compiler, find_cxx_compiler, find_gradle, is_clang

ROOT = Path(__file__).resolve().parent.parent
LOGS = ROOT / "tests" / ".cache" / "logs"
OUTPUT_LINES_ON_FAILURE = 60


@dataclass
class Port:
    name: str
    folder: str
    commands: list[list[str]]


def cmake_port(folder: str, compiler_flag: str, compiler: str, extra: list[str]) -> list[list[str]]:
    build = f"build/test-{Path(compiler).name}"
    return [
        ["cmake", "-S", ".", "-B", build, "-G", "Ninja", f"{compiler_flag}={compiler}",
         "-DCMAKE_BUILD_TYPE=Debug", "-Wno-dev", *extra],
        ["cmake", "--build", build],
        ["ctest", "--test-dir", build, "--output-on-failure", "--timeout", "120"],
    ]


def c_commands() -> list[list[str]]:
    return cmake_port("c", "-DCMAKE_C_COMPILER", find_c_compiler(), [])


def cpp_commands() -> list[list[str]]:
    compiler = find_cxx_compiler()
    extra = (["-DCMAKE_CXX_FLAGS=-stdlib=libc++", "-DCMAKE_EXE_LINKER_FLAGS=-stdlib=libc++"]
             if is_clang(compiler) else [])
    return cmake_port("cplusplus", "-DCMAKE_CXX_COMPILER", compiler, extra)


RUN_IO = str(ROOT / "tests" / "run_io.py")


def io_step(port: str) -> list[str]:
    return [sys.executable, RUN_IO, port]


def ports() -> list[Port]:
    return [
        Port("c", "c", [*c_commands(), io_step("c")]),
        Port("cpp", "cplusplus", [*cpp_commands(), io_step("cpp")]),
        Port("java", "java", [[find_gradle(ROOT / "java"), ":lib:test", "--no-daemon"], io_step("java")]),
        Port("csharp", "csharp", [["dotnet", "run", "--project", "Morfo.Tests"],
                                  ["dotnet", "build", "Morfo.IoDriver", "--nologo", "-v", "quiet"], io_step("csharp")]),
        Port("go", "go", [["go", "test", "./..."], ["go", "build", "-o", ".iodriver", "./internal/iodriver"], io_step("go")]),
        Port("rust", "rust", [["cargo", "test", "--quiet"], ["cargo", "build", "--quiet", "--example", "iodriver"], io_step("rust")]),
        Port("javascript", "javascript", [["npm", "test", "--silent"], io_step("javascript")]),
        Port("typescript", "typescript", [["npm", "test", "--silent"], io_step("typescript")]),
        Port("python", "python", [[sys.executable, "-m", "unittest", "discover", "-s", "tests"], io_step("python")]),
        Port("ruby", "ruby", [["ruby", "-Ilib", "-Itest", "-e",
                               'Dir.glob("test/**/*_test.rb").sort.each { |f| require File.expand_path(f) }'], io_step("ruby")]),
    ]


def run_port(port: Port) -> tuple[bool, float, Path]:
    LOGS.mkdir(parents=True, exist_ok=True)
    log = LOGS / f"{port.name}.log"
    started = time.monotonic()
    passed = True
    with log.open("w", encoding="utf-8") as out:
        for command in port.commands:
            out.write(f"$ {' '.join(command)}\n")
            out.flush()
            status = subprocess.run(
                command, cwd=ROOT / port.folder, stdin=subprocess.DEVNULL,
                stdout=out, stderr=subprocess.STDOUT,
            ).returncode
            if status != 0:
                out.write(f"exit status {status}\n")
                passed = False
                break
    return passed, time.monotonic() - started, log


def main() -> int:
    known = ports()
    wanted = {name.lower() for name in sys.argv[1:]}
    unknown = wanted - {port.name for port in known}
    if unknown:
        print(f"unknown port: {', '.join(sorted(unknown))}", file=sys.stderr)
        print(__doc__, file=sys.stderr)
        return 2

    failed = []
    for port in known:
        if wanted and port.name not in wanted:
            continue
        missing = next((c[0] for c in port.commands if shutil.which(c[0]) is None), None)
        if missing:
            print(f"{port.name:11} FAILED   {missing} not found on PATH")
            failed.append(port.name)
            continue
        passed, seconds, log = run_port(port)
        print(f"{port.name:11} {'passed' if passed else 'FAILED':8} {seconds:7.1f}s", flush=True)
        if not passed:
            failed.append(port.name)
            print(*log.read_text(encoding="utf-8").splitlines()[-OUTPUT_LINES_ON_FAILURE:], sep="\n")

    if failed:
        print(f"\nfailed: {', '.join(failed)}")
        return 1
    print("\nall passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
