#!/usr/bin/env python3
"""Names the library had and has no more, looked for where they must not come back.

A rename leaves the old name behind in a comment, a README or a doc table, where no
compiler looks. Each row is a pattern and the tracked files it is looked for in; the
scope is per port, since a name retired in one is current in another (`read_ln` is
Rust's, `morfo_read_n` is C's). The list is empty until a name is retired.

    python3 tests/retired_names.py        # from the repository root
"""

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# (what it was, the pattern, where it is looked for)
RETIRED = []

SKIPPED = ("tests/retired_names.py",)


def tracked(scopes):
    listed = subprocess.run(
        ["git", "ls-files", "--", *scopes], cwd=ROOT, capture_output=True, text=True, check=True
    ).stdout.split("\n")
    return [name for name in listed if name and not name.startswith(SKIPPED)]


def main():
    found = []
    for what, pattern, scopes in RETIRED:
        wanted = re.compile(pattern)
        for name in tracked(scopes):
            try:
                text = (ROOT / name).read_text(encoding="utf-8")
            except (UnicodeDecodeError, FileNotFoundError, IsADirectoryError):
                continue
            for number, line in enumerate(text.split("\n"), start=1):
                if wanted.search(line):
                    found.append(f"{name}:{number}: {what}: {line.strip()[:120]}")
    print("\n".join(found) or "no retired name is back")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
