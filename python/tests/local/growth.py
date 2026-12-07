"""How the tokenizer's time grows when its input doubles: one long line and many
short ones. Run by hand, not by discovery: it reads a clock.

    PYTHONPATH=python python3 python/tests/local/growth.py
"""

import pathlib
import subprocess
import sys
import time

PYTHON_DIR = pathlib.Path(__file__).resolve().parents[2]
PROGRAM = "import sys\nsys.path.insert(0, {path!r})\nfrom morfo import read\nread(int, {n})\n"


def seconds(stdin, n):
    program = PROGRAM.format(path=str(PYTHON_DIR), n=n)
    start = time.perf_counter()
    done = subprocess.run([sys.executable, "-c", program], input=stdin, capture_output=True)
    elapsed = time.perf_counter() - start
    if done.returncode != 0:
        raise SystemExit(done.stderr.decode())
    return elapsed


def measure(name, make):
    print(name)
    previous = None
    for n in (100_000, 200_000, 400_000, 800_000):
        elapsed = seconds(make(n), n)
        ratio = "" if previous is None else f"  ratio {elapsed / previous:.2f}"
        print(f"  n={n:>7}: {elapsed:.3f}s{ratio}")
        previous = elapsed


if __name__ == "__main__":
    measure("one long line", lambda n: (" ".join(["7"] * n) + "\n").encode())
    measure("one token per line", lambda n: ("\n".join(["7"] * n) + "\n").encode())
