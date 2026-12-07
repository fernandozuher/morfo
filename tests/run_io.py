"""
Runs the input-and-output fixtures through a real process in each port.

Usage:
    python3 tests/run_io.py [port ...]

Each port has a small driver program (a tiny interpreter of the fixture's
operations) that reads stdin through morfo and prints what it got. The port must
already be built: tests/run_all.py runs this after building each port.
"""

from __future__ import annotations

import math
import os
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tests" / "shared"))
sys.path.insert(0, str(ROOT / "tests"))

from io_fixtures import FIXTURES  # noqa: E402
from run_tests import find_c_compiler, find_cxx_compiler  # noqa: E402

TIMEOUT_SECONDS = 30
# Long enough for the slowest port's runtime to be up and blocked in its first read, and for
# each byte to wake it on its own. Written faster, the bytes pile up in the pipe and arrive as one.
DRIBBLE_START_SECONDS = 1.0
DRIBBLE_GAP_SECONDS = 0.05
CACHE = ROOT / "tests" / ".cache"


def cmake_driver(folder, find_compiler):
    # MORFO_IO_BUILD names another build folder, relative to the port's; CI builds through presets.
    # The compiler is looked for only without it: a machine that built with gcc-14 may have none
    # under the names find_compiler knows.
    build = os.environ.get("MORFO_IO_BUILD") or f"build/test-{Path(find_compiler()).name}"
    return [str(ROOT / folder / build / "tests" / "io_driver")]


def c_command():
    return cmake_driver("c", find_c_compiler)


def cpp_command():
    return cmake_driver("cplusplus", find_cxx_compiler)


COMMANDS = {
    "c": c_command,
    "cpp": cpp_command,
    "cs": lambda: ["dotnet", str(ROOT / "csharp/Morfo.IoDriver/bin/Debug/net10.0/Morfo.IoDriver.dll")],
    "java": lambda: ["java", "-cp", str(ROOT / "java/lib/build/classes/java/main"), str(ROOT / "java/lib/src/test/io/IoDriver.java")],
    "go": lambda: [str(ROOT / "go/.iodriver")],
    "rs": lambda: [str(ROOT / "rust/target/debug/examples/iodriver")],
    "js": lambda: ["node", str(ROOT / "javascript/tests/io_driver.js")],
    "ts": lambda: ["node", str(ROOT / "typescript/tests/io_driver.ts")],
    "py": lambda: [sys.executable, str(ROOT / "python/tests/io_driver.py")],
    "rb": lambda: ["ruby", f"-I{ROOT / 'ruby/lib'}", str(ROOT / "ruby/test/io_driver.rb")],
}
PORT_NAMES = {"c": "c", "cpp": "cpp", "csharp": "cs", "java": "java", "go": "go", "rust": "rs",
              "javascript": "js", "typescript": "ts", "python": "py", "ruby": "rb"}


def close_stdin():
    os.close(0)


def dribble(command, data, env):
    """Runs a program whose standard input arrives one byte per write."""
    process = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
    time.sleep(DRIBBLE_START_SECONDS)
    try:
        for byte in data:
            process.stdin.write(bytes([byte]))
            process.stdin.flush()
            time.sleep(DRIBBLE_GAP_SECONDS)
    except BrokenPipeError:
        pass  # it stopped reading, and the expected output decides whether it should have
    try:
        process.stdin.close()
    except BrokenPipeError:
        pass
    stdout, stderr = process.stdout.read(), process.stderr.read()
    process.wait(timeout=TIMEOUT_SECONDS)
    return subprocess.CompletedProcess(command, process.returncode, stdout, stderr)


def run_fixture(port, command, fixture):
    expected = fixture.alt.get(port, fixture.expected)
    env = {**os.environ, "PYTHONPATH": str(ROOT / "python")}
    kwargs = dict(stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=TIMEOUT_SECONDS, env=env)
    if fixture.closed_stdin:
        proc = subprocess.run(command + fixture.program, preexec_fn=close_stdin, stdin=None, close_fds=False, **kwargs)
    elif fixture.dribble:
        proc = dribble(command + fixture.program, fixture.stdin, env)
    else:
        proc = subprocess.run(command + fixture.program, input=fixture.stdin, **kwargs)
    lines = proc.stdout.decode("utf-8", errors="replace").splitlines()
    if proc.returncode < 0:
        return False, [*lines, f"<killed by signal {-proc.returncode}>"], proc
    if proc.returncode != 0:
        # A driver prints "!" itself where it can catch the failure; C and an
        # uncaught crash end the process instead, which counts the same.
        lines = [*lines, "!"]
    if fixture.lenient:
        return True, lines, proc
    return same_lines(lines, expected), lines, proc


def same_lines(lines, expected):
    if len(lines) != len(expected):
        return False
    for got, want in zip(lines, expected):
        if want.startswith("~") and got.startswith("~"):
            got_value, want_value = float(got[1:]), float(want[1:])
            # A NaN equals nothing, itself included: two of them are the same answer here.
            if got_value != want_value and not (math.isnan(got_value) and math.isnan(want_value)):
                return False
        elif got != want:
            return False
    return True


def main():
    requested = sys.argv[1:] or list(COMMANDS)
    selected = [PORT_NAMES.get(p, p) for p in requested]
    failures = 0
    total = 0
    for port in selected:
        command = COMMANDS[port]()
        port_failures = 0
        for fixture in FIXTURES:
            if fixture.only and port not in fixture.only:
                continue
            if port in fixture.except_:
                continue
            total += 1
            try:
                ok, lines, proc = run_fixture(port, command, fixture)
            except subprocess.TimeoutExpired:
                ok, lines, proc = False, ["<timeout>"], None
            if not ok:
                port_failures += 1
                expected = fixture.alt.get(port, fixture.expected)
                shown = [ln[:80] for ln in lines][:6]
                wanted = [ln[:80] for ln in expected][:6]
                stderr = (proc.stderr.decode("utf-8", "replace")[:200] if proc else "")
                print(f"{port}: fixture {fixture.name}: expected {wanted}, got {shown} {stderr}")
        print(f"{port}: {port_failures} of {sum(1 for f in FIXTURES if (not f.only or port in f.only) and port not in f.except_)} fixtures failed")
        failures += port_failures
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
