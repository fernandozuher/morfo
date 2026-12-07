"""Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers."""

import sys

import morfo


def quoted(s):
    out = ['"']
    for ch in s:
        if ch in '%",[]{}:' or ord(ch) < 0x20 or ord(ch) == 0x7F:
            out.append(f"%{ord(ch):02X}")
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


def run(op):
    if op == "int" or op == "long":
        print(morfo.read(int))
    elif op == "float":
        print(f"~{morfo.read(float)}")
    elif op == "str":
        print(quoted(morfo.read(str)))
    elif op.startswith("ints:"):
        print("[" + ",".join(map(str, morfo.read(int, int(op[5:])))) + "]")
    elif op == "ln_ints":
        print("[" + ",".join(map(str, morfo.readln(int, list))) + "]")
    elif op == "ln_strs":
        print("[" + ",".join(map(quoted, morfo.readln(str, list))) + "]")
    elif op == "skip":
        morfo.skip_input()
    elif op.startswith("skip_n:"):
        morfo.skip_input(int(op[7:]))
    elif op == "skip_ln":
        morfo.skip_input_ln()


try:
    for arg in sys.argv[1:]:
        run(arg)
except Exception:  # noqa: BLE001 - the fixture only asks whether it failed
    print("!")
