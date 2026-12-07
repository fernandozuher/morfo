# morfo — Python

Ergonomic competitive-programming input reading, plus the helpers Python leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to PyPI yet. Until it is:

```bash
pip install /path/to/morfo/python
```

Requires Python 3.12 or later — `reduce_many` uses PEP 695 generic syntax.

## 30 seconds

```python
import morfo

n = morfo.read(int)              # one token
arr = morfo.read(int, n)         # n tokens, may span lines
line = morfo.readln(int, list)   # every token on one line

total, biggest = morfo.reduce_many(arr, lambda a, x: a + x, 0,
                                        max, float("-inf"))
```

Reading is token-based: every function draws from one cursor over stdin, so calls
compose in the order you write them.

## API

| Function | Description |
|---|---|
| `read(cast)` | one token, cast |
| `read(cast, n)` | `n` tokens as a `list` — may span lines |
| `readln(cast)` | one line, split — a lazy `map` object |
| `readln(cast, container)` | one line, split, collected into `list`, `tuple`, `set` or `frozenset` |
| `skip_input(n=1)` | discard `n` tokens |
| `skip_input_ln()` | discard the rest of the line |
| `reduce_many(values, op, seed, …)` | N folds in one pass, returned as a tuple |
| `or_if_none(*values)` | first non-`None` |
| `or_if_falsy(*values)` | first truthy |
| `count_if(values, predicate)` | how many values satisfy `predicate`, in one pass |
| `unique_by(values, key)` | collapse adjacent runs sharing a key, in place |
| `distinct(values)` | a new list with every duplicate removed, first occurrence kept |
| `group_by(values, key)` | a `dict` from each key to its elements, keys in first-seen order |
| `nth_element(values, k)` | the element a sort would put at `k`, placed there in place, in O(n) |
| `search(values, sub)` | where `sub` starts inside `values`, or `-1` |
| `mismatch(a, b)` | where two sequences first differ — their common prefix length |
| `binary_search(values, x)` | whether `x` is in a list sorted ascending — a `bool` |
| `minmax(values)` | `(smallest, largest)` in one pass |
| `sign(n)` | `-1`, `0` or `1` |
| `trailing_zeros(n)` | zero bits below the lowest set bit; positive `n` only |
| `with_char_at(s, i, c)` | the string with position `i` replaced |

Reading past end of input raises `EOFError`; a token that does not cast raises
whatever the cast raises, normally `ValueError`.

A token is whatever the cast takes. `int` and `float` take a little more than the
decimal grammar the typed ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)): `1_000`, a digit of any script
(`٣` is 3), and `1e400` as `inf`.

## What this port deliberately omits

Python's stdlib already is most of morfo, so this is the smallest port:

| Not here | Use instead |
|---|---|
| `print`/`println` | `print(*values, sep=...)` |
| `counter` | `collections.Counter` |
| `count` | `list.count` |
| `sum`, `max`, `min` | the builtins |
| `gcd`, `lcm` | `math.gcd(*a)`, `math.lcm(*a)` |
| `sort` | `sorted`, `list.sort` |
| `unique` (adjacent) | `unique_by(values, lambda x: x)`, or `itertools.groupby` |
| `at` | `a[-1]` |
| `idiv` | `//` |
| `popcount` | `int.bit_count()` |
| `lower_bound`, `upper_bound` | `bisect.bisect_left`, `bisect.bisect_right` |
| `count_substring`, `reverse` | `str.count`, `s[::-1]` |

## Notes

- **`read` has no `container` argument**, unlike `readln`. Wrap the result instead —
  `set(read(str, 3))`. A list is already the natural intermediate and Python's
  constructors are shorter than an extra parameter.
- **`readln` without a container** returns a `map` object over the already-split
  line, so it is safe to hold, but it is not lazily *reading* — the line is consumed
  when you call it.
- **`or_if_falsy`'s falsy set is morfo's**, not Python's `bool()`: `Decimal(0)` and
  `Fraction(0)` are falsy here. Beyond that it follows the language — `__bool__`
  first, then `__len__` — so a class of your own answers for itself.
- **`unique_by` is adjacent, not distinct.** It collapses runs, so it is a full
  deduplication only on input already sorted by the key — `sort` first otherwise.
  The `seen`-set and `dict`-comprehension idioms are distinct-by-key, a different
  operation that costs a hash map and, in the `dict` form, keeps the *last* of each
  group.
- **`distinct` is not `unique_by`.** It removes every repeat wherever it sits and
  keeps the first; its elements must be hashable, and an unhashable one raises
  `TypeError` rather than falling back to a quadratic scan. It is
  `list(dict.fromkeys(values))` under the name the operation has.
- **`group_by` is not `itertools.groupby`**, which groups *consecutive runs*: on
  unsorted input it hands back the same key as several groups, each an iterator
  that empties once the next is read. `group_by` gathers every element with a key
  into that key's one list, calls `key` once per element and returns a plain
  `dict`, not a `defaultdict`.
- **`nth_element` rearranges the list it is given** and returns the element at `k`;
  both sides of `k` are left in no particular order. A negative `k` raises
  `IndexError` rather than counting from the end. It is an introselect — a
  median-of-three quickselect that sorts the remaining slice if it has narrowed
  `2 log2 n` times without finishing — so it costs O(n) where `sorted(values)[k]`
  costs O(n log n).
- **`binary_search` needs the list sorted ascending**; unsorted, the answer is
  unspecified but never an exception. It is `bisect_left` plus the two checks a
  hand-written call forgets — the index inside the list, and the value there equal.
- **`minmax` makes one pass**, so it takes a generator where `min(xs), max(xs)`
  finds the second call empty. An empty input raises `ValueError`; ties give the
  first smallest and the first largest, exactly as `min` and `max` do.
- **`trailing_zeros(0)` raises**, where a fixed-width host answers 32 or 64: a
  Python `int` has no width, so there is no bound to report. A negative `n` raises
  for the same reason.
- **`with_char_at` rejects a negative index** rather than counting from the end, and
  raises past the end rather than appending — the two ways the `s[:i] + c + s[i+1:]`
  sandwich it replaces goes quietly wrong.
- **The tokenizer reads one line at a time**, with `sys.stdin.readline()`, splits
  it once with `str.split()` and hands its tokens out of the list. `readline()`
  blocks only until the next newline, so an interactive run is not held until end
  of input. Swapping `sys.stdin` still works as a seam: what was buffered is
  dropped whenever the object behind `sys.stdin` changes.

## Development

```bash
# the doctests in each function's docstring — silent when they all pass
python3 -m doctest morfo/{binary_search,count_if,distinct,group_by,minmax,mismatch,nth_element,search,sign,trailing_zeros,unique_by,with_char_at}.py

# what CI runs
python3 -m unittest discover -s tests       # the suite
python3 ../tests/run_io.py python           # the shared I/O fixtures
python3 -m build --wheel --outdir /tmp/wheel    # needs `pip install build`

PYTHONPATH=. python3 examples/basic.py < input.txt    # the example
```

The functions taking their input as arguments carry their contract's edges as
doctests: the empty input, the not-found answer, and each error they raise. The
reading functions have none — they draw on `sys.stdin` — and are named one by one
above rather than globbed because `python3 -m doctest` runs a file as a top-level
module, which the ones importing `.common` cannot be.
