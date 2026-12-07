#!/usr/bin/env python3
"""Builds and runs growth.c at -O2. By hand, not in ctest: it reads the clock."""

import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "build" / "growth"
OUT.mkdir(parents=True, exist_ok=True)
sources = sorted((ROOT / "MorfoLibrary" / "src").glob("*.c"))
subprocess.run(["clang", "-std=c2x", "-O2", "-I", str(ROOT / "MorfoLibrary" / "include"),
                "-I", str(ROOT / "MorfoLibrary" / "src"),
                *map(str, sources), str(ROOT / "tests" / "local" / "growth.c"),
                "-o", str(OUT / "growth")], check=True)
sys.exit(subprocess.run([str(OUT / "growth")]).returncode)
