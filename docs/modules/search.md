# Module: `search`

Finding a **position** in an already-materialized sequence: where a value belongs,
where a subsequence starts, where two sequences part — and, once, whether a value is there at all. Reads no
input — compose it with [`io.input`](io-input.md). Five functions:

| | |
|---|---|
| `lower_bound` | the first position not before `value`, in a sorted sequence |
| `upper_bound` | the first position after `value`, in a sorted sequence |
| `binary_search` | whether `value` is present, in a sorted sequence |
| `search` | where a subsequence begins |
| `mismatch` | where two sequences first differ |

The module is a package of its own where a port has package boundaries at all —
`morfosearch` in Go — and folds into the port's existing surface where it does not.

Every one but `binary_search` hands back an index, never an element and never an iterator: an index is
the one answer all ten hosts can express, and it is what the caller slices, inserts
at, or compares against the length.

**The inclusion rule**, as in [math.md](math.md): a port implements a function here
only when its own stdlib has no route to it, or one that is a trap. The omissions
below are deliberate.

## `lower_bound` and `upper_bound`

Both take a sequence **already sorted ascending** and a value, and answer with an
index in `[0, n]`. `lower_bound` gives the first position whose element is not less
than `value` — the insertion point that keeps the sequence sorted and puts `value`
before its equals. `upper_bound` gives the first position whose element is greater —
the insertion point that puts it after. The half-open range
`[lower_bound(v, x), upper_bound(v, x))` is exactly the run of elements equal to `x`,
and its length is how many there are.

| Language | `lower_bound` | `upper_bound` |
|---|---|---|
| C | `morfo_lower_bound(v, n, x)` → `size_t` | `morfo_upper_bound(v, n, x)` → `size_t` |
| C# | `LowerBound(values, x)` → `int` | `UpperBound(values, x)` → `int` |
| Java | `Search.lowerBound(values, x)` → `int` | `Search.upperBound(values, x)` → `int` — both with `T[]`, `int[]`, `long[]` and `double[]` arms, as `Elements.at` already has |
| JavaScript | `lowerBound(values, x)` → `number` | `upperBound(values, x)` → `number` |
| TypeScript | `lowerBound<T>(values: readonly T[], x: T): number` | `upperBound<T>(…): number` |
| C++ | *(omitted — `std::ranges::lower_bound`)* | *(omitted — `std::ranges::upper_bound`)* |
| Go | *(omitted — `slices.BinarySearch` returns the lower bound)* | *(omitted — `sort.Search`)* |
| Rust | *(omitted — `slice::partition_point`)* | *(omitted — same)* |
| Python | *(omitted — `bisect.bisect_left`)* | *(omitted — `bisect.bisect_right`)* |
| Ruby | *(omitted — `Array#bsearch_index`)* | *(omitted — same)* |

| Concern | Decision |
|---|---|
| precondition | sorted ascending; an unsorted sequence gives an unspecified index, never a crash |
| empty input | `0` from both |
| value above every element | `n` from both |
| comparison | `<` for `lower_bound`, `<=` for `upper_bound`; one comparison per step |
| cost | O(log n) comparisons, O(1) space; no allocation |
| midpoint | `lo + (hi - lo) / 2`, never `(lo + hi) / 2` — the sum overflows on a large array |

**Why Java and C# qualify, having a binary search each.** `Collections.binarySearch`
and `List<T>.BinarySearch` answer a different question: *some* index of an equal
element, unspecified which when there are several, and the bitwise complement of the
insertion point when there is none. Two things follow at every call site — the
`if (i < 0) i = ~i` correction, and the fact that even a hit is not the *first*
equal element, so counting a run or inserting before its equals is still wrong.
dotnet/runtime #111500 is open on exactly this; nothing is agreed, so the port
stands.

**JavaScript and TypeScript have no binary search at all**, so the alternative is the
five-line loop, written twice (once per bound) at every call site — and written with
`(lo + hi) >> 1`, which is not just an overflow but a silent truncation to 32 bits.

**C has `bsearch`**, which is `Collections.binarySearch`'s problem plus a comparator
function per type: it reports a hit or `NULL`, so an insertion point cannot be
recovered from it at all.

## `binary_search`

Whether a value is present in a sequence **already sorted ascending**: a `bool`, not
a position. It is `lower_bound` followed by one equality test, under the name the
question has.

| Language | Call |
|---|---|
| C | `morfo_binary_search(v, n, x)` → `bool` |
| JavaScript | `binarySearch(values, x)` → `boolean` |
| TypeScript | `binarySearch<T>(values: readonly T[], x: T): boolean` |
| Python | `binary_search(values: Sequence[T], x: T) -> bool` |
| C++ | *(omitted — `std::ranges::binary_search`)* |
| Go | *(omitted — `slices.BinarySearch` returns `(index, found)`)* |
| Rust | *(omitted — `slice::binary_search(…).is_ok()`)* |
| Java | *(omitted — `Collections.binarySearch(…) >= 0`)* |
| C# | *(omitted — `BinarySearch(…) >= 0`)* |
| Ruby | *(omitted — `Array#bsearch`)* |

| Concern | Decision |
|---|---|
| precondition | sorted ascending, as for `lower_bound`; an unsorted sequence gives an unspecified answer, never a crash |
| empty input | `false` |
| comparison | `<` to find the lower bound, then the host's equality on the element found there — `==`, and `===` in JavaScript and TypeScript, so a NaN is never found |
| cost | O(log n) comparisons, O(1) space |

**Java and C# are omitted although they need `>= 0`**: their searches report a hit as
a non-negative index, so the membership question is one comparison away and cannot
go wrong. **Python** qualifies for the two statements `bisect_left` costs — find the
index, then check it is inside the list *and* holds the value; forgetting the first
check raises `IndexError` on a value above every element. **C**'s `bsearch` wants a
comparator per type and the key passed by address. **JavaScript and TypeScript** have
no binary search at all.

## `search`

The index where `sub` first occurs inside `values` as a contiguous run, or the
port's own "not found" answer. An empty `sub` is found at `0`, matching every host's
substring search.

| Language | Call | Not found |
|---|---|---|
| C | `morfo_search(v, n, sub, m)` → `size_t` | `n` |
| Go | `Search[T comparable](vs, sub []T) int` | `-1` |
| JavaScript | `search(values, sub)` → `number` | `-1` |
| TypeScript | `search<T>(values: readonly T[], sub: readonly T[]): number` | `-1` |
| Python | `search(values, sub) -> int` | `-1` |
| C++ | *(omitted — `std::ranges::search`)* | — |
| Java | *(omitted — `Collections.indexOfSubList`)* | — |
| C# | *(omitted — `MemoryExtensions.IndexOf`)* | — |
| Rust | *(omitted — `windows(m).position(…)`)* | — |
| Ruby | *(omitted — `each_cons(m).find_index`)* | — |

| Concern | Decision |
|---|---|
| empty `sub` | `0` |
| `sub` longer than `values` | not found |
| equality | the host's own, as in `count` — `==` in Go, C and Python, `===` in JS/TS |
| cost | O(n·m) comparisons worst case, O(1) space — a plain scan, no preprocessing |

**Not found diverges, and follows the host.** Four ports say `-1`, the answer
`strings.Index`, `indexOf` and `str.find` all give in those languages. C says `n`,
because `morfo`'s C results are `size_t` and a negative index cannot be spelled;
`n` is the past-the-end answer C++ gives with an iterator, and it compares cleanly
against the length the caller already has.

**No Boyer–Moore, no KMP.** The naive scan is what every one of these ports'
hand-written folds already does, and preprocessing costs an allocation the caller
did not ask for. A port may switch algorithms later without changing this contract.

## `mismatch`

The first index at which two sequences differ — equivalently, the length of their
common prefix. When one is a prefix of the other, that is `min(len(a), len(b))`, so
the result is always an index into both.

| Language | Call |
|---|---|
| C | `morfo_mismatch(a, n, b, m)` → `size_t` |
| Go | `Mismatch[T comparable](a, b []T) int` |
| Python | `mismatch(a, b) -> int` |
| C++ | *(omitted — `std::ranges::mismatch`)* |
| Java | *(omitted — `Arrays.mismatch`)* |
| C# | *(omitted — `MemoryExtensions.CommonPrefixLength`)* |
| Rust | *(omitted — `zip(…).position(…)`)* |
| JavaScript | *(omitted — `findIndex((x, i) => x !== b[i])`)* |
| TypeScript | *(omitted — same)* |
| Ruby | *(omitted — `zip(b).index { … }`)* |

| Concern | Decision |
|---|---|
| equal sequences | the common length |
| either empty | `0` |
| result | **never negative and never absent** — Java's `Arrays.mismatch` returns `-1` for equal inputs, and this does not: the common-prefix reading is total, and `-1` forces a branch at every call site |
| cost | O(min(n, m)) comparisons, O(1) space |

**Java's `-1` is the one place this design leaves a host behind**, and Java is
omitted here anyway, so no port has to carry both readings. The three ports that
qualify have no answer at all today: Go and C write the same two-line `while`, and
Python's `next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)` silently
returns `None` — not an index — when one is a prefix of the other.
