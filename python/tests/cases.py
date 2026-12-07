"""Runs a shared case file against a call; the format is in tests/shared/model.py."""

import math
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parents[2]
CASES = ROOT / "tests" / "shared" / "cases"


def number(text):
    return float(text)


def inside(field):
    return field[1:-1]


def split(field):
    return inside(field).split(",") if inside(field) else []


def unescape(s):
    return re.sub(r"%([0-9A-F]{2})", lambda m: chr(int(m[1], 16)), s)


class Row:
    def __init__(self, fields):
        self.fields = fields

    def field(self, i):
        return self.fields[3 + i]

    def integer(self, i):
        return int(self.field(i))

    def float(self, i):
        return number(self.field(i))

    def ints(self, i):
        return [int(s) for s in split(self.field(i))]

    def floats(self, i):
        return [number(s) for s in split(self.field(i))]

    def str(self, i):
        return unescape(inside(self.field(i)))

    def strs(self, i):
        return [unescape(inside(s)) for s in split(self.field(i))]

    def nints(self, i):
        return [None if s == "null" else int(s) for s in split(self.field(i))]


def even(x):
    return x % 2 == 0


def key3(x):
    return abs(x) % 3


def escape(s):
    out = ['"']
    for ch in s:
        if ch in '%",[]{}:' or ord(ch) < 0x20 or ord(ch) == 0x7F:
            out.append(f"%{ord(ch):02X}")
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


def render(v):
    if v is None:
        return "null"
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, int):
        return str(v)
    if isinstance(v, float):
        return "~" + repr(v)
    if isinstance(v, str):
        return escape(v)
    if isinstance(v, dict):
        return "{" + ",".join(f"{render(k)}:{render(v[k])}" for k in sorted(v)) + "}"
    if isinstance(v, (list, tuple, map)):
        return "[" + ",".join(render(x) for x in v) + "]"
    raise TypeError(f"no canonical text for {v!r}")


def tokens(s):
    return [t for t in re.split(r"[\[\],]", s.removeprefix("~")) if t]


def equal_numbers(a, b):
    x, y = number(a), number(b)
    if math.isnan(x) or math.isnan(y):
        return math.isnan(x) and math.isnan(y)
    return x == y and math.copysign(1.0, x) == math.copysign(1.0, y)


def matches(actual, expected):
    if "~" not in actual and "~" not in expected:
        return actual == expected
    a, b = tokens(actual), tokens(expected)
    return len(a) == len(b) and all(equal_numbers(x, y) for x, y in zip(a, b))


def run(test, name, fn):
    failures = []
    for line in (CASES / f"{name}.txt").read_text(encoding="utf-8").split("\n"):
        if not line or line.startswith("#"):
            continue
        fields = line.split("\t")
        if fields[1] != "*" and "py" not in fields[1].split(","):
            continue
        expected = fields[-1]
        try:
            actual = fn(Row(fields))
        except Exception as e:  # noqa: BLE001 - any failure is the expected "!" here
            actual = "!" if expected == "!" else f"! {e!r}"
        if not matches(actual, expected):
            failures.append(f'case {fields[0]} concern "{fields[2]}": expected {expected}, got {actual}')
    test.assertEqual(failures[:20], [])
