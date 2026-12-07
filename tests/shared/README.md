# The shared cases

One table of cases, run against all ten ports, so that the same operation on the
same input is checked everywhere and the ports can be seen to agree.

```
python3 tests/shared/generate.py     # rewrite the cases and the native tests
python3 tests/shared/concerns.py     # every Concern row tied to a test?
```

- `ops.py` — one entry per function: its arguments, and the call for each port
  that has it. A port with no entry does not have the function; the parity
  tables of `docs/modules/*.md` decide which.
- `table.py` — the cases: rows written from the module docs' Concern rows, and
  exhaustive and seeded-random rows whose answers come from `reference.py`.
- `reference.py` — small reference implementations, written apart from every
  port and on purpose not by the library's algorithm. A hand-written row is
  checked against them when the table is built.
- `model.py` — the format of a case and the canonical text of an answer.
- `generate.py` — writes `cases/*.txt` and one test file per module into each
  port's own test folder. Those are committed, and marked as generated.
- `concerns.py`, `concerns.txt` — the tie from each Concern row to a test.

A shared case holds values every port's element type can represent (32 bits,
signed). Overflow, each type's own boundaries, laziness, aliasing and the kind of
error a failure raises are per-port: they live in each port's own tests.

Expected answers come from the module docs and from `reference.py`, never from
the output of the function under test. When a test fails, the expected answer is
not changed to make it pass.
