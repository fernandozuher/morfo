"""Runs a small program against morfo in a real process, stdin on a pipe.

The readers keep a module-level cursor over the process's stdin, so each case
gets a process of its own. The program prints `repr`s, one per line; the tests
compare them with literals written from docs/modules/io-input.md.
"""

import os
import pathlib
import subprocess
import sys

PYTHON_DIR = pathlib.Path(__file__).resolve().parents[1]
HEADER = """\
import sys
from morfo import read, readln, skip_input, skip_input_ln
"""
# Long enough for a loaded machine: a guard against a hang, not a time limit.
TIMEOUT_SECONDS = 120


def environment(encoding):
    # Fixed so that the answer does not depend on the locale the tests run
    # under: a C locale decodes stdin with surrogateescape, a UTF-8 one strictly.
    return {**os.environ, "PYTHONPATH": str(PYTHON_DIR), "PYTHONIOENCODING": encoding}


def run(program, stdin=b"", encoding="utf-8:strict"):
    return subprocess.run(
        [sys.executable, "-c", HEADER + program],
        input=stdin,
        capture_output=True,
        env=environment(encoding),
        timeout=TIMEOUT_SECONDS,
    )


def output(program, stdin=b"", encoding="utf-8:strict"):
    """The lines a program printed; it must have ended cleanly."""
    done = run(program, stdin, encoding)
    if done.returncode != 0:
        raise AssertionError(f"exit {done.returncode}\n{done.stderr.decode(errors='replace')}")
    return done.stdout.decode("utf-8").splitlines()


def raises(program, stdin=b"", encoding="utf-8:strict"):
    """The name of the exception a program ended with, from its last stderr line."""
    done = run(program, stdin, encoding)
    if done.returncode == 0:
        raise AssertionError(f"ended cleanly, printing {done.stdout!r}")
    if done.returncode < 0:
        raise AssertionError(f"killed by signal {-done.returncode}")
    return done.stderr.decode("utf-8", errors="replace").strip().splitlines()[-1].split(":")[0]
