#!/usr/bin/env python3
"""
A seeded byte-mutation fuzz of morfo_read's tokenizer and parsers, through a
pipe, under ASan and UBSan. Apple Clang has no libFuzzer here, so this is a
loop: mutate a small corpus, run the target, and flag anything but a clean
exit or the library's own failure (status 1 with a "morfo:" message).

    python3 c/tests/local/fuzz_read.py [iterations] [seed]

Not part of ctest: it is slow and the process-per-input cost is the point of
having it run by hand. Failures are saved under c/build/fuzz/crashes.
"""

from __future__ import annotations

import pathlib
import random
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "build" / "fuzz"
TARGET = OUT / "fuzz_read"
SOURCES = sorted((ROOT / "MorfoLibrary" / "src").glob("*.c")) + [
    pathlib.Path(__file__).resolve().parent / "fuzz_read.c",
]
SANITIZERS = "-fsanitize=address,undefined"

OPERATIONS = ["iiii", "lLld", "ffss", "n", "a", "r", "R", "kKS", "m", "riRdsS", "SSrm", "dnrs"]
SEEDS = [
    b"1 2 3 4 5 6\n7 8 9 0\n",
    b"-5 +7 0 2147483647 -2147483648 9223372036854775807\n",
    b"3.5 -0.25 1e3 1e-300 inf nan 0x1p3\n",
    b"word another longer-token\nsecond line here\n\n\nthird\n",
    b"\xef\xbb\xbf1 2\r\n3 4\r\n",
    b"   \t\n\v\f 1\n  2  ",
    b"999999999999999999999999 1e999 -1e999 abc 12a a12\n",
    b"1\x00 2\x00 3 \x00x\n",
    b"\xff\xfe\x80 12 \xc3\xa9 \n",
]
INTERESTING = [b" ", b"\n", b"\r\n", b"\t", b"\x00", b"\xff", b"\xef\xbb\xbf", b"-", b"+", b".",
               b"e", b"x", b"1", b"9" * 40, b"0" * 40, b"inf", b"nan", b"\\", b"%n", b"%s"]


def mutate(rng: random.Random, data: bytes) -> bytes:
    buf = bytearray(data)
    for _ in range(rng.randint(1, 8)):
        choice = rng.random()
        at = rng.randint(0, len(buf)) if buf else 0
        if choice < 0.3:
            buf[at:at] = rng.choice(INTERESTING)
        elif choice < 0.5 and buf:
            buf[min(at, len(buf) - 1)] = rng.randrange(256)
        elif choice < 0.65 and buf:
            del buf[at:at + rng.randint(1, 6)]
        elif choice < 0.8:
            buf[at:at] = bytes(rng.randrange(256) for _ in range(rng.randint(1, 20)))
        elif choice < 0.9 and buf:
            start = rng.randint(0, len(buf) - 1)
            buf[at:at] = buf[start:start + rng.randint(1, 16)]
        elif choice < 0.97:
            # A token far past the tokenizer's first buffer doubling.
            buf[at:at] = rng.choice([b"7", b"x", b"\xff"]) * rng.randint(16, 4096)
        else:
            del buf[at:]
    return bytes(buf)


def build() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["clang", "-std=c2x", "-g", "-O1", SANITIZERS, "-fno-sanitize-recover=all",
         "-I", str(ROOT / "MorfoLibrary" / "include"), "-I", str(ROOT / "MorfoLibrary" / "src"),
         *map(str, SOURCES), "-o", str(TARGET)],
        check=True,
    )


def main() -> int:
    iterations = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 20261109
    build()
    rng = random.Random(seed)
    crashes = OUT / "crashes"
    crashes.mkdir(exist_ok=True)
    env = {"ASAN_OPTIONS": "abort_on_error=0:detect_leaks=0", "UBSAN_OPTIONS": "print_stacktrace=1"}
    failures = 0
    outcomes = {"clean": 0, "rejected": 0}
    for i in range(iterations):
        operations = rng.choice(OPERATIONS)
        data = mutate(rng, rng.choice(SEEDS))
        try:
            done = subprocess.run([str(TARGET), operations], input=data, capture_output=True,
                                  timeout=10, env=env)
        except subprocess.TimeoutExpired:
            done = None
        stderr = done.stderr if done is not None else b""
        rejected = done is not None and done.returncode == 1 and stderr.startswith(b"morfo:")
        clean = done is not None and done.returncode == 0 and not stderr
        if clean:
            outcomes["clean"] += 1
        elif rejected:
            outcomes["rejected"] += 1
        else:
            failures += 1
            name = crashes / f"{seed}-{i}-{operations}.bin"
            name.write_bytes(data)
            print(f"FAIL iteration {i}, operations {operations}, saved {name}", flush=True)
            if done is not None:
                print(stderr.decode(errors="replace")[:2000], flush=True)
    print(f"{iterations} inputs, seed {seed}: {outcomes['clean']} clean, "
          f"{outcomes['rejected']} rejected with a message, {failures} failures")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
