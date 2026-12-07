#!/usr/bin/env python3
"""
Builds tests/local/growth.cpp under GCC 16 and prints how each measured row
grows as its input doubles: 2.0 per step is linear, 4.0 quadratic, flat is
O(log) or better. Real time, so it stays out of CTest and CI.

Usage: python3 cplusplus/tests/local/growth.py
"""

import shutil
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
BUILD = HERE.parent.parent / "build" / "local-g++-16"


def main() -> int:
    compiler = shutil.which("g++-16")
    if compiler is None:
        print("g++-16 not found")
        return 1
    subprocess.run(["cmake", "-S", str(HERE), "-B", str(BUILD), "-G", "Ninja",
                    f"-DCMAKE_CXX_COMPILER={compiler}", "-DCMAKE_BUILD_TYPE=Release", "-Wno-dev"], check=True)
    subprocess.run(["cmake", "--build", str(BUILD), "--target", "growth"], check=True)
    done = subprocess.run([str(BUILD / "growth")], check=True, capture_output=True, text=True)
    for line in done.stdout.splitlines():
        name, *values = line.split()
        if ":" in values[0]:
            print(f"{name}: " + "  ".join(values))
            continue
        ratios = "  ".join(f"{float(b) / max(float(a), 1e-9):.2f}" for a, b in zip(values, values[1:]))
        print(f"{name:26s} per-doubling {ratios}   (seconds {' '.join(values)})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
