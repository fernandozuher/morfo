"""
What a shared case is, and how it is written down.

A case file holds one case per line, tab-separated:

    id  ports  concern  arg...  expected

`ports` is `*` or a comma list, narrowing who runs the line. `concern` is the
Concern row of docs/modules/*.md the line stands for, or `exhaustive` or
`random`. `expected` is the answer in the canonical text every port renders its
result into, or `!` for "this call must fail, the way the port fails".

The canonical text is JSON-shaped and small enough to parse by hand in C:
integers bare, `true`/`false`, `null`, lists `[1,2]`, maps `{1:2,3:4}` sorted by
key, strings in double quotes with `%`, `"`, `,`, `[`, `]`, `{`, `}`, `:` and
control characters written `%XX`, and non-ASCII left as UTF-8. A float result is
written `~0.5` and compared as a number, NaN equal to NaN and -0.0 unequal to 0.0.
"""

from __future__ import annotations

import math
from dataclasses import dataclass, field

ALL_PORTS = ("c", "cpp", "cs", "java", "go", "rs", "js", "ts", "py", "rb")
ERROR = "!"
ESCAPED = '%",[]{}:'


def esc(s: str) -> str:
    out = []
    for ch in s:
        if ch in ESCAPED or ord(ch) < 0x20 or ord(ch) == 0x7F:
            out.append(f"%{ord(ch):02X}")
        else:
            out.append(ch)
    return "".join(out)


def float_text(x: float) -> str:
    if math.isnan(x):
        return "nan"
    if math.isinf(x):
        return "inf" if x > 0 else "-inf"
    return repr(x)


def render(value) -> str:
    """The canonical text of a Python value."""
    if value is None:
        return "null"
    if value is True:
        return "true"
    if value is False:
        return "false"
    if isinstance(value, int):
        return str(value)
    if isinstance(value, float):
        return "~" + float_text(value)
    if isinstance(value, str):
        return f'"{esc(value)}"'
    if isinstance(value, dict):
        return "{" + ",".join(f"{render(k)}:{render(v)}" for k, v in sorted(value.items())) + "}"
    if isinstance(value, (list, tuple)):
        if value and all(isinstance(x, float) for x in value):
            return "~[" + ",".join(float_text(x) for x in value) + "]"
        return "[" + ",".join(render(x) for x in value) + "]"
    raise TypeError(f"no canonical text for {value!r}")


class Error:
    """Expected answer of a call that must fail."""


@dataclass
class Row:
    args: tuple
    expected: object
    concern: str
    only: frozenset[str] | None = None


@dataclass
class Op:
    name: str
    module: str
    args: list[str]
    ret: str
    ports: dict[str, list[str]]
    reference: object = None
    rows: list[Row] = field(default_factory=list)
    c_arms: tuple[str, ...] = ("int", "long", "llong")
    doc: str = ""

    def add(self, *args, concern, only=None, expected=None):
        self.rows.append(Row(args, expected, concern, frozenset(only) if only else None))
        return self


REGISTRY: dict[str, Op] = {}

ALIASES = {"jsts": ("js", "ts")}


def op(name, module, args, ret, reference=None, c_arms=("int", "long", "llong"), doc="", **ports) -> Op:
    templates: dict[str, list[str]] = {}
    for key, value in ports.items():
        spelled = [value] if isinstance(value, str) else list(value)
        for port in ALIASES.get(key, (key,)):
            assert port in ALL_PORTS, port
            templates[port] = spelled
    new = Op(name, module, args.split(), ret, templates, reference, c_arms=c_arms, doc=doc or name)
    REGISTRY[name] = new
    return new


def cases(name: str, *rows):
    """rows: (args-tuple, expected, concern[, only])"""
    target = REGISTRY[name]
    for row in rows:
        args, expected, concern, *rest = row
        if not isinstance(args, tuple):
            args = (args,)
        target.rows.append(Row(args, expected, concern, frozenset(rest[0]) if rest else None))
