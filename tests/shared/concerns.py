"""
Ties every `Concern` row of docs/modules/*.md to a test, or to the reason it has none.

    python3 tests/shared/concerns.py

A row is tied when the shared table has a case whose concern names it, or when
tests/shared/concerns.txt lists it. Each line there is
`file | section | concern | where the test is, or "untestable: why"`. Exits 1
and lists what is untied, so CI catches a Concern row added without a test.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import table  # noqa: E402,F401  (fills the registry)
from model import REGISTRY  # noqa: E402

ROOT = HERE.parent.parent
DOCS = ROOT / "docs" / "modules"
LISTED = HERE / "concerns.txt"
# Rows that say something about the cases themselves, not about a Concern.
MARKS = {"exhaustive", "random"}


def clean(text: str) -> str:
    text = text.replace("&#124;", "|").replace("`", "").replace("*", "")
    return re.sub(r"\s+", " ", text).strip()


def section_key(heading: str) -> str:
    return clean(heading.lstrip("#")).split(" — ")[0].strip()


def doc_rows():
    for path in sorted(DOCS.glob("*.md")):
        section = ""
        in_table = False
        for line in path.read_text(encoding="utf-8").splitlines():
            if line.startswith("##"):
                section = section_key(line)
                in_table = False
            elif line.startswith("| Concern"):
                in_table = True
            elif in_table and line.startswith("|---"):
                continue
            elif in_table and line.startswith("|"):
                yield path.name, section, clean(line.strip("|").split("|")[0])
            elif in_table:
                in_table = False


def shared_ties():
    ties = set()
    for op in REGISTRY.values():
        section = clean(op.doc).split(" — ")[0]
        for row in op.rows:
            if row.concern not in MARKS:
                ties.add((section, clean(row.concern)))
    return ties


def listed_ties():
    ties = {}
    if LISTED.exists():
        for raw in LISTED.read_text(encoding="utf-8").splitlines():
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            doc, section, concern, where = (part.strip() for part in line.split(" | ", 3))
            ties.setdefault((doc, section, clean(concern)), []).append(where)
    return ties


def main() -> int:
    shared = shared_ties()
    listed = listed_ties()
    rows = list(doc_rows())
    missing = []
    in_shared = in_list = untestable = 0
    for doc, section, concern in rows:
        if (section, concern) in shared:
            in_shared += 1
        elif (doc, section, concern) in listed:
            in_list += 1
            untestable += all(where.startswith("untestable") for where in listed[(doc, section, concern)])
        else:
            missing.append(f"{doc} | {section} | {concern}")
    stale = [k for k in listed if k not in {(d, s, c) for d, s, c in rows}]
    gone = sorted({w.split("::")[0] for ws in listed.values() for w in ws
                   if not w.startswith("untestable") and not (ROOT / w.split("::")[0]).exists()})
    print(f"{len(rows)} Concern rows: {in_shared} in the shared table, {in_list} listed ({untestable} untestable in every port), {len(missing)} untied")
    for item in missing:
        print("untied:", item)
    for doc, section, concern in stale:
        print("no such row:", doc, "|", section, "|", concern)
    for where in gone:
        print("no such test file:", where)
    return 1 if missing or stale or gone else 0


if __name__ == "__main__":
    sys.exit(main())
