# Module: `combinatorics`

Enumerating the arrangements of a sequence. Reads no input — compose it with
[`io.input`](io-input.md). Four functions:

| | |
|---|---|
| `combinations` | every unordered selection of `r` elements |
| `permutations` | every ordered selection of `r` elements |
| `next_permutation` | the next arrangement in lexicographic order, in place |
| `prev_permutation` | the previous one, in place |

This is the module with the widest gap in the corpus: **eight of the ten ship
nothing at all**. Python (`itertools`) and Ruby (`Array#combination`,
`Array#permutation`) are the exceptions, and C++ has the in-place pair but not the
generators.

**The inclusion rule**, as in [math.md](math.md), still governs — it simply admits
almost everyone here.

## `combinations` and `permutations`

Both take a sequence and a size `r`, and yield selections **by position, not by
value**: a repeated element yields repeated selections, exactly as `itertools` does.
Order is lexicographic in the positions of the input, so the input's own order is
what the output follows; the input is never sorted.

`combinations(values, r)` yields each set of `r` positions once, in increasing
position order. `permutations(values, r)` yields each ordered `r`-tuple; `r` may be
omitted where the host allows a default, and then means `n` — every full ordering.

| Language | `combinations` | `permutations` | Yields |
|---|---|---|---|
| C++ | `combinations(range, r)` | `permutations(range, r)` | a lazy single-pass `view` of `vector<T>` |
| C# | `Combinations(values, r)` | `Permutations(values, r)` | `IEnumerable<T[]>`, lazily |
| Java | `Combinatorics.combinations(values, r)` | `Combinatorics.permutations(values, r)` | `Stream<List<T>>`, lazily |
| Go | `Combinations[T any](vs []T, r int) iter.Seq[[]T]` | `Permutations[T any](vs []T, r int) iter.Seq[[]T]` | `iter.Seq`, lazily |
| Rust | `combinations(values, r)` | `permutations(values, r)` | `Combinations` and `Permutations`, each a fused `Iterator<Item = Vec<T>>` |
| JavaScript | `combinations(values, r)` | `permutations(values, r)` | a generator of arrays |
| TypeScript | `combinations<T>(values: readonly T[], r: number): Generator<T[]>` | `permutations<T>(…)` | a generator |
| C | *(deferred — no container to hand back)* | *(deferred — same)* | — |
| Python | *(omitted — `itertools.combinations`, `itertools.permutations`)* | *(omitted — same)* | — |
| Ruby | *(omitted — `Array#combination`, `Array#permutation`)* | *(omitted — same)* | — |

| Concern | Decision |
|---|---|
| `r` out of range | `r < 0` is an error, raised **at the call** and not at the first step — a lazy port would otherwise report it wherever the sequence is finally consumed; `r > n` yields nothing (an empty sequence, not a failure) |
| `r == 0` | yields exactly one empty selection, as `itertools` does |
| laziness | lazy in every port that has a lazy sequence — the count is `C(n, r)` and materializing it is what the caller is trying to avoid |
| buffer reuse | **never**: each yielded selection is a fresh array, so collecting them is safe |
| duplicates | not eliminated; positions are what is enumerated |
| the input | random-access and sized — selections are index-based, which is what makes the by-position order cheap; a linked list is rejected rather than walked. Where a port's idiom is a lazy sequence (C#'s `IEnumerable`), the input is materialized on the first step: **lazy in output, not in input**, so an endless source hangs |
| passes | the lazy ports' sequences are single-pass in C++ (a view holding its own stepping state) and restartable elsewhere; collect once if you need it twice |
| cost | O(r) per item. Live space beyond the input is O(r) for `combinations`; `permutations` keeps `itertools`' index and cycle bookkeeping, which is O(n) |

**Why the buffer is not reused.** The lazy ports could yield one scratch array over
and over, which is faster and is what a hand-written enumerator usually does. It is
also the shape that makes `[...combinations(v, 2)]` return N copies of the last
selection. The allocation is the price of an iterator that composes.

**C is deferred, not omitted.** Yielding `C(n, r)` arrays means either allocating
a jagged array the caller has to free, or a visitor callback; both are shapes no
other function in the C port takes. The operation belongs there, and the deferral
can be reopened.

## `next_permutation` and `prev_permutation`

Rearrange the sequence **in place** into the next (or previous) arrangement in
lexicographic order, and report whether there was one. When there is not —
`next_permutation` on a descending sequence, `prev_permutation` on an ascending one
— the sequence is left wrapped around to the other end (ascending, and descending
respectively) and the result is `false`, which is exactly what
`std::next_permutation` does and what makes the do-while loop over every permutation
terminate.

| Language | Call | Result |
|---|---|---|
| C | `morfo_next_permutation(v, n)`, `morfo_prev_permutation(v, n)` | `bool` |
| C# | `NextPermutation(values)`, `PrevPermutation(values)` | `bool` |
| Java | `Combinatorics.nextPermutation(values)`, `…prevPermutation(values)` | `boolean` |
| Go | `NextPermutation[T cmp.Ordered](vs []T) bool`, `PrevPermutation` | `bool` |
| Rust | `next_permutation<T: Ord>(values: &mut [T]) -> bool`, `prev_permutation` | `bool` |
| JavaScript | `nextPermutation(values)`, `prevPermutation(values)` | `boolean` |
| TypeScript | `nextPermutation<T>(values: T[]): boolean` | `boolean` |
| C++ | *(omitted — `std::ranges::next_permutation`)* | — |
| Python | *(omitted — `itertools.permutations` enumerates instead)* | — |
| Ruby | *(omitted — `Array#permutation` enumerates instead)* | — |

| Concern | Decision |
|---|---|
| ordering | the host's own `<` on the element type; a comparator arm is not offered |
| empty or single element | no next arrangement: returns `false`, leaves the input alone |
| duplicates | handled — the sequence walks the distinct arrangements, each once |
| cost | amortized O(1) swaps per call, O(n) worst case, no allocation |

**Why in place, when `permutations` exists.** They answer different questions.
`permutations` enumerates from the outside and needs O(n!) time to reach the end;
`next_permutation` steps one arrangement at a time inside a loop the caller already
has, allocating nothing — which is why C++ ships it and why contest code reaches for
it. Python and Ruby are omitted because their generators are the idiom there, not
because the operation is unwanted.
