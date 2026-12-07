# Module: `collections`

Operations over a collection that are neither I/O nor arithmetic. Reads no input —
compose it with [`io.input`](io-input.md). Twenty-seven functions:

| | |
|---|---|
| `counter` | a frequency map over a range |
| `count` | the occurrences of one value |
| `count_if` | the values satisfying a predicate |
| `reduce_many` | N folds in a single pass |
| `at` | positional access accepting a negative index |
| `sort` | in place, ascending |
| `unique` | adjacent deduplication in place, with an optional key |
| `distinct` | every duplicate removed, the first of each kept in order |
| `is_sorted` | whether it is already in order |
| `transform` | apply a function to every element, in place |
| `partition` | the elements a predicate keeps, and the rest |
| `take_while` / `drop_while` | the leading run, and everything after it |
| `rotate` | move the front to the back, in place |
| `chunk` | consecutive blocks of a fixed size |
| `windows` | every consecutive run of a fixed size |
| `shuffle` | a uniform random order, in place |
| `sample` | k elements, without replacement |
| `get_or` | a map lookup with a fallback, in one probe |
| `group_by` | a map from each key to the elements that produced it |
| `nth_element` | the k-th smallest in its place, the rest on either side |
| `merge` | two sorted sequences into one, in linear time |
| `smallest` / `largest` | the k smallest or largest, sorted |
| `chunk_by` | the runs of neighbours a predicate keeps together |
| `zip_longest` | pairs until the longer sequence ends, the shorter filled |
| `choice` | one element at random |

Positions are [`search`](search.md); arrangements are
[`combinatorics`](combinatorics.md); set relations are [`sets`](sets.md).

How much of a collection each needs varies. `reduce_many` takes a lazy sequence
wherever the host has one — consuming a once-only source is its whole point.
`counter` materializes. `at` needs random access, so it is the one function here
that cannot take a sequence at all.

**The inclusion rule**, as in [math.md](math.md): a port implements a function here
only when its own stdlib has no route to it, or one that is a trap. The omissions
below are deliberate.

## `counter`

| Language | Call | Where it lives |
|---|---|---|
| C++ | `counter(range)`, `counter<Map>(range)` | module `morfo.collections` |
| C# | `Counter.Of(IEnumerable<T>)` | `Morfo.Collections` |
| Java | `Counter.of(Iterable<T>)` | package `morfo.collections` |
| Go | `Counter[T comparable](vs []T) map[T]int` | package `morfocollections` |
| Rust | `counter<T, I>(values: I) -> HashMap<T, usize>` | crate root |
| JavaScript | `counter(values)` → `Map` | *(no module boundary)* |
| TypeScript | `counter<T>(Iterable<T>): Map<T, number>` | *(no module boundary)* |
| Python | *(omitted — `collections.Counter`)* | — |
| Ruby | *(omitted — `Enumerable#tally`)* | — |
| C | `morfo_counter(v, n, &len)` → a sorted array of `{value, count}`, with `morfo_counter_get(entries, len, x)` beside it | `morfo/counter.h` |

**C ships it without a hash map.** Counting with a hash table would mean shipping
one, a data structure and a larger commitment than the rest of the port makes. So
`morfo_counter` hands back a *sorted array of pairs* instead of a map: it sorts a
copy and run-length encodes it, and the result is one allocation the caller frees,
with `morfo_counter_get` doing a binary search over it. The trade is stated rather
than hidden — O(n log n) to build instead of O(n), and O(log n) per lookup instead
of O(1) — and it buys an ordered result, which a hash map would not give. The entries are one struct per type arm
(`morfo_counter_entry_int`, …) rather than a tagged union, so reading `entry.value`
needs no discriminant.

Python and Ruby stay omitted, and always will: `Counter` and `tally` already are
this.

C# keeps `Counter.Of` even though .NET 9 added `CountBy`, which returns
`IEnumerable<KeyValuePair<K,int>>` — a lazy sequence, not a lookup, so reaching a
count still costs a `ToDictionary`.

JavaScript and TypeScript use a `Map`, not a plain object: an object keyed by
arbitrary input is a prototype-pollution hazard and coerces every key to a string.

## `count` and `count_if`

`count` matches a value, `count_if` a predicate. Both exist separately from
`counter` because neither needs a map: one value's frequency costs O(1) extra space
rather than one entry per distinct value.

| Language | `count` | `count_if` | Result |
|---|---|---|---|
| Go | `Count[T comparable](vs []T, target T) int` | `CountFunc[T any](vs []T, pred func(T) bool) int` | `int` |
| JavaScript | `count(values, target)` | `countIf(values, predicate)` | `number` |
| TypeScript | `count<T>(values: Iterable<T>, target: T)` | `countIf<T>(values: Iterable<T>, predicate)` | `number` |
| C | `morfo_count(v, n, target)` | `morfo_count_if(v, n, pred)` — function pointer | `size_t` |
| C++ | *(omitted — `std::ranges::count`)* | *(omitted — `std::ranges::count_if`)* | — |
| C# | *(omitted — `Enumerable.Count`)* | *(omitted — `Enumerable.Count(predicate)`)* | — |
| Java | *(omitted — `Collections.frequency`)* | *(omitted — `stream().filter(p).count()`)* | — |
| Rust | *(omitted — `.filter(…).count()`)* | *(omitted — same)* | — |
| Python | *(omitted — `list.count`)* | `count_if(values, predicate)` | — |
| Ruby | *(omitted — `Array#count`)* | *(omitted — `Array#count { }`)* | — |

| Concern | Decision |
|---|---|
| empty input | counts 0 everywhere; never an error |
| equality | SameValueZero in JS/TS, the language's own `==` in Go and C |
| extra space | O(1) in all five; the input is never materialized |
| input | Go and C take an array; JS/TS and Python take any iterable, so generators work |
| C's type arms | six, `char` included |

The five ports are the ones whose stdlib offers no way to count matches in one pass
without allocating. Go's proposal for a `slices.Count` was declined, not deferred,
so nothing is arriving to shadow it.

**Python has `count_if` but not `count`.** `list.count(value)` is the value form and
is why `count` is omitted there; the predicate form has no name at all, and the
idiom `sum(1 for x in xs if pred(x))` is a generator expression read as a count —
which is how the corpus this port is measured against files it, as a workaround
rather than a route. `count_if` restores the pair.

**Equality diverges.** JS and TS implement SameValueZero, so `count([NaN], NaN)` is
1; Go and C use `==`, so the same call is 0. Each follows its host's own notion of
sameness rather than a shared fiction — the same choice `max`/`min` make for NaN in
[math.md](math.md).

Naming: Go spells the predicate form `CountFunc`, following `slices.IndexFunc` and
`slices.ContainsFunc`; every other port spells it `countIf`, following
`count_if`/`Count(predicate)`.

`count` sitting next to `counter` is a real collision — two names one letter apart
for related but distinct operations. It is accepted because both names are the
established ones for what they do.

## `sort`

In place, ascending — only where the host's own sort is a trap or a ceremony.

| Language | Call | Where it lives |
|---|---|---|
| JavaScript | `sort(values)` — numeric, in place, returns `values` | `src/sort.js` |
| TypeScript | `sort(values: number[]): number[]` | `src/sort.ts` |
| C | `morfo_sort(v, n)` — five numeric arms | `morfo/sort.h` |
| C++ | *(omitted — `std::ranges::sort`)* | — |
| C# | *(omitted — `Array.Sort`, `OrderBy`)* | — |
| Java | *(omitted — `Arrays.sort`)* | — |
| Go | *(omitted — `slices.Sort`)* | — |
| Rust | *(omitted — `slice::sort`)* | — |
| Python | *(omitted — `list.sort`, `sorted`)* | — |
| Ruby | *(omitted — `Array#sort!`)* | — |

**JavaScript is admitted for a silent wrong answer.** `[2, 10, 1].sort()` gives
`[1, 10, 2]`, because the default comparator sorts lexicographically. `sort(values)`
supplies a numeric comparator. It uses `<`/`>` rather than `a - b`, which would give
`NaN` for `Infinity - Infinity`. It sorts in place and returns the same array, so
the caller's array is modified.

**A NaN sorts last** in the three ports, after `Infinity`, where a typed array's
sort puts it. `<` and `>` alone make a NaN equal to everything, which is not an
order a sort may be handed: `Array#sort` then leaves the numbers around it
unsorted, and for C's `qsort` it is undefined. `is_sorted` still answers false for
the result, since a NaN neighbour is never in order there.

**C is admitted for ceremony plus a trap.** `qsort` needs a comparator function per
type, and the obvious `return a - b` overflows for large or opposite-signed
operands. `morfo_sort` supplies `(x > y) - (x < y)`, which cannot; its `double`
and `float` arms put a NaN last, as above.

## `unique`

Adjacent deduplication in place: full deduplication on sorted input, `sort` first
otherwise. Adjacent rather than order-preserving-distinct, matching the host
operations it stands beside.

| Language | Call | Where it lives |
|---|---|---|
| C++ | `unique(container&)` — erases in place, returns the container | module `morfo.collections` |
| C | `morfo_unique(v, n)` — returns the new length | `morfo/unique.h` |
| Go | *(omitted — `slices.Compact`)* | — |
| Rust | *(omitted — `Vec::dedup`)* | — |
| JavaScript | *(omitted — `[...new Set(a)]`)* | — |
| TypeScript | *(omitted — same)* | — |
| C# | *(omitted — `Distinct()`)* | — |
| Java | *(omitted — `stream().distinct()`)* | — |
| Python | *(omitted — `set`, `dict.fromkeys`)* | — |
| Ruby | *(omitted — `Array#uniq!`)* | — |

**C++ is admitted for its own most infamous idiom.** `std::unique` returns an
iterator to the new end and removes nothing; forgetting the follow-up
`erase(first, last)` leaves the tail in place. `morfo::unique` is the erase-remove
pair under one name. C returns the new length for the same reason, since it has no
container to shrink.

## `reduce_many`

N folds over one sequence in a single pass. Folds are given as alternating operation
and seed; results come back positionally, each keeping its own accumulator type.

```
sum, biggest, joined = reduce_many(values, add, 0, max, -inf, concat, "")
```

| Language | Call | Result | Where it lives |
|---|---|---|---|
| C++ | `reduce_many(range, op, seed, …)` | `std::tuple<A...>` | module `morfo.collections` |
| C# | `values.AggregateMany(op, seed, …)` | `(A, B, …)` | `Morfo.Collections` |
| Java | `ReduceMany.of(stream, op, seed, …)` | `Reduced2<A,B>` … `Reduced8<…>` | package `morfo.collections` |
| Go | `ReduceMany3(seq, op, seed, …)` | `(A, B, C)` | package `morfocollections` |
| Rust | `reduce_many!(iter, op, seed, …)` | `(A, B, …)` | crate root (exported macro) |
| Python | `reduce_many(values, op, seed, …)` | `tuple[A, B, …]` | module `morfo` |
| Ruby | `reduce_many(values, op, seed, …)` | `Array` | module `Morfo` |
| TypeScript | `reduceMany(values, op, seed, …)` | tuple type | *(no module boundary)* |
| JavaScript | `reduceMany(values, op, seed, …)` | `Array` | *(no module boundary)* |
| C | `morfo_reduce_many(v, n, op, &acc, …)` | out-params | `morfo/reduce_many.h` |

| Concern | Decision |
|---|---|
| seed | **mandatory** on every fold — the function is total; empty input returns the seeds unchanged |
| argument shape | alternating `op, seed`, not grouped pairs |
| input | lazy sequence wherever the host has one, traversed exactly once |
| accumulator types | heterogeneous — each fold keeps its own |
| arity | unbounded in C++, Python, Ruby, JS; **2–8** in TS, Go, C#, Rust, Java, C |
| evaluation order | left fold, folds applied in argument order per element |
| cost | O(n·k) operation calls, O(k) space, one traversal |

**Why it exists.** k separate folds need k traversals, which a once-only source
cannot supply — and collecting it into a container first is the allocation the
lazy source was avoiding. This is the one function in morfo present in all ten
ports, because every host has the problem and none has the operation. Java's
`Collectors.teeing` is the closest, and caps at two.

**Arity is bounded where the type system requires it.** The five ports with an
unbounded form are those where the result needs no distinct type per arity. The
other five must name one — `Reduced2`..`Reduced8` in Java, a tuple arity in Go, C#,
Rust and C — so the ceiling is where the enumeration stops.

**Java is the only port where morfo ships a type.** `Reduced2`..`Reduced8` exist
because Java has no tuple: the alternatives were `Object[]` (loses every
accumulator's type), `List<Object>` (same), or a caller-supplied assembler (moves
work to the call site). Records give named, typed accessors at no runtime cost.

**C uses out-parameters** because there is nothing to return into: no tuple, no
multiple return values, and a struct per arity would be the Java problem without
records. It is the one port where the results do not come back in the expression.

**C# spells it `AggregateMany`**, following `Aggregate`, the BCL's name for a fold;
`ReduceMany` there would name an operation the language does not have. It is an
extension method for the same reason — a fold over a sequence takes the host's
chainable form.

## `at`

The element at a position, where a negative index counts from the end: `-1` is the
last element, `-n` the first. An index that lands outside is reported, never wrapped
further.

| Language | Call | Result | Where it lives |
|---|---|---|---|
| C++ | `at(range, index)` | `range_reference_t<R>` | module `morfo.collections` |
| Java | `Elements.at(values, index)` | the element | package `morfo.collections` |
| Go | `At[S ~[]E, E any](vs S, i int) E` | the element | package `morfocollections` |
| Rust | `at(values: &[T], index: isize) -> &T` | `&T` | crate root |
| C | `morfo_at(v, n, i)` | lvalue | `morfo/at.h` |
| Python | *(omitted — `a[-1]`)* | — | — |
| Ruby | *(omitted — `a[-1]`)* | — | — |
| C# | *(omitted — `a[^1]`)* | — | — |
| JavaScript | *(omitted — `a.at(-1)`)* | — | — |
| TypeScript | *(omitted — `a.at(-1)`)* | — | — |

| Concern | Decision |
|---|---|
| index type | signed everywhere — `range_difference_t`, `int`, `isize`, `ptrdiff_t` |
| out of range | the host's own failure: C++ and Java throw, Go and Rust panic, C asserts |
| write access | **read-only**; C++ and C get an assignable result for free |
| input | random-access and sized; never a lazy sequence |
| empty input | always out of range, reported with the index the caller asked for |

The rule here is narrower than `count`'s: `at` is admitted only where the host has
*no* negative-index spelling at all, not merely a more verbose one. The five
omissions all have a direct one. Nothing comparable is arriving in Go or Rust.

**Read-only is the contract**, but C++ returns `range_reference_t<R>` and C an
lvalue, both of which are assignable — making them read-only would cost a copy in
C++ and a second macro in C. The contract is what callers should rely on; the
assignability is an artefact.

**Rust panics rather than returning `Option`.** `at` exists to be terser than
`values[values.len() - 1]`, which itself panics; returning `Option` would put an
`unwrap` back at every call site.

**Java's is `Elements.at`, not `Element.of`.** Java needs a class to hold the
method, and the collection is plural — `Elements.at(values, -1)` reads as a position
within a collection, which is what it is.

Note the C++ result is a reference into the range: binding it to `auto` from an
rvalue range leaves it dangling once the temporary dies.

## `is_sorted`

Whether the sequence is in ascending order, comparing each element with the one
before it. Non-strict: equal neighbours are sorted. Every port that has it also takes a
**comparator**, the order a sort with that comparator would produce: `cmp(previous, value)`
must not be positive.

| Language | Call |
|---|---|
| C | `morfo_is_sorted(v, n)` → `bool`; `morfo_is_sorted_by(v, n, cmp)` with the comparator `morfo_max_by` takes |
| C# | `IsSorted(values)` → `bool`; `IsSorted(values, Comparison<T> cmp)` |
| Java | `Sequences.isSorted(values)` → `boolean`, with `T[]`, `int[]`, `long[]` and `double[]` arms beside the generic one, as `Elements.at` already has; `Sequences.isSorted(values, Comparator<? super T> cmp)` |
| JavaScript | `isSorted(values)` → `boolean`; `isSorted(values, cmp)`, `cmp` shaped as `Array.prototype.sort`'s |
| TypeScript | `isSorted<T>(values: Iterable<T>): boolean`; `isSorted<T>(values: Iterable<T>, cmp: (a: T, b: T) => number): boolean` |
| C++ | *(omitted — `std::ranges::is_sorted`)* |
| Go | *(omitted — `slices.IsSorted`)* |
| Rust | *(omitted — `slice::is_sorted`)* |
| Python | *(omitted — `all(a <= b for a, b in pairwise(values))`)* |
| Ruby | *(omitted — `each_cons(2).all?`)* |

| Concern | Decision |
|---|---|
| empty or one element | **true** |
| ordering | the host's own `<`/`compareTo`. The test is `!(previous <= value)`, not `value < previous`: only the first rejects a `NaN` neighbour, which is what makes the row below true |
| NaN | a `NaN` neighbour makes every comparison false, so a sequence containing one is not sorted — the host's own answer, not a special case. Java says it twice: the primitive `double[]` arm answers that way, while the boxed arm goes through `Double.compareTo`, which is total and puts `NaN` above everything, so `isSorted(List.of(1.0, NaN))` is true. Both are the host's own, and the port documents each on its own arm. C# is a third answer: a generic `T` has no `<`, so it orders through `IComparable<T>`, where `NaN` sorts *below* every number — `{NaN, 1.0}` is sorted there and `{1.0, NaN}` is not |
| early exit | at the first pair out of order |
| cost | O(n) comparisons, O(1) space |

**Why five ports qualify for a one-liner.** None of them has the operation: Java
spells it `IntStream.range(0, n - 1).allMatch(i -> …)`, C# zips the sequence with
its own tail, JS and TS index into the array from inside `every`, and C writes the
loop. Each is a place to get the boundary wrong — `n - 1`, `i + 1`, the empty case
— for a question with a one-word name.

## `transform`

Apply a function to every element **in place**, and return the same container. The
in-place sibling of the host's own `map`, which returns a new one.

| Language | Call |
|---|---|
| C | `morfo_transform(v, n, f)` — function pointer, six type arms |
| C# | `Transform(values, f)` → the same `IList<T>` |
| Go | `Transform[S ~[]E, E any](vs S, f func(E) E) S` |
| JavaScript | `transform(values, f)` → `values` |
| TypeScript | `transform<T>(values: T[], f: (value: T) => T): T[]` |
| C++ | *(omitted — `std::ranges::transform(v, v.begin(), f)`)* |
| Java | *(omitted — `List.replaceAll`)* |
| Rust | *(omitted — `iter_mut().for_each`)* |
| Python | *(omitted — `values[:] = map(f, values)`)* |
| Ruby | *(omitted — `map!`)* |

| Concern | Decision |
|---|---|
| result type | the element type is unchanged — this is not `map`, which may change it |
| order | front to back, so a function reading the container sees the elements it has already written |
| empty input | returns it unchanged |
| return value | the input, so a call can be chained; the caller's container is modified either way |
| cost | O(n) calls, no allocation |

**Four ports write the same index loop today** — `for (int i = 0; i < n; i++) v[i] =
f(v[i])` in C#, JS and TS, and `for i, x := range vs { vs[i] = f(x) }` in Go — for
an operation Java, Ruby and Python all have under a name. C# is the interesting one:
`Select` is right there, and it allocates a whole second sequence.

## `partition`

The elements satisfying a predicate, and the rest, keeping each group in the input's
own order.

| Language | Call | Result |
|---|---|---|
| C | `morfo_partition(v, n, pred)` → `size_t` | in place: the count kept, with the kept elements first |
| Go | `Partition[S ~[]E, E any](vs S, pred func(E) bool) (S, S)` | two new slices, of the type of `vs` |
| JavaScript | `partition(values, predicate)` | `[kept, rest]` |
| TypeScript | `partition<T>(values: Iterable<T>, predicate: (value: T) => boolean): [T[], T[]]` | a tuple |
| C++ | *(omitted — `std::ranges::partition`)* |
| Java | *(omitted — `Collectors.partitioningBy`)* |
| C# | *(omitted — `ToLookup(pred)`)* |
| Rust | *(omitted — `Iterator::partition`)* |
| Python | *(omitted — `filter` + `filterfalse`)* |
| Ruby | *(omitted — `Array#partition`)* |

| Concern | Decision |
|---|---|
| stability | **stable** in both groups — the reason C's is a stable partition and not `std::partition`'s swap dance |
| empty input | two empty groups (C: 0). Go's are `nil` rather than empty non-`nil` slices: `len` and `slices.Equal` cannot tell the two apart, and it keeps the call allocation-free when a group stays empty |
| passes | one; the predicate is called exactly once per element |
| C's shape | in place, because C has no pair to return and no second array to allocate for the caller to free; the split index is the whole answer |
| cost | O(n) predicate calls; one allocation per group where groups are returned, none in C. C pays for that in moves rather than memory: a stable partition with no buffer is the recursive halve-and-rotate, O(n log n) moves and O(log n) of stack |

## `take_while` and `drop_while`

The longest leading run satisfying a predicate, and everything after it. Together
they cover the sequence: `take_while` ++ `drop_while` is the input.

| Language | `take_while` | `drop_while` | Result |
|---|---|---|---|
| C | `morfo_take_while(v, n, pred)` | `morfo_drop_while(v, n, pred)` | `size_t` — the prefix length, which is also where the rest starts |
| Go | `TakeWhile[S ~[]E, E any](vs S, pred func(E) bool) S` | `DropWhile` | a **subslice**, no allocation |
| JavaScript | `takeWhile(values, predicate)` | `dropWhile(values, predicate)` | a lazy generator |
| TypeScript | `takeWhile<T>(values: Iterable<T>, predicate)` | `dropWhile<T>(…)` | `Generator<T>` |
| C++ | *(omitted — `views::take_while`, `views::drop_while`)* | — | — |
| Java | *(omitted — `Stream.takeWhile`, `dropWhile`)* | — | — |
| C# | *(omitted — `TakeWhile`, `SkipWhile`)* | — | — |
| Rust | *(omitted — `Iterator::take_while`, `skip_while`)* | — | — |
| Python | *(omitted — `itertools.takewhile`, `dropwhile`)* | — | — |
| Ruby | *(omitted — `take_while`, `drop_while`)* | — | — |

| Concern | Decision |
|---|---|
| the predicate | called once per element up to and including the first failure, never after |
| empty input | an empty result from both |
| laziness | JS and TS return generators, so an infinite source works and nothing is copied; Go returns a view of the caller's own array, capped so an `append` to it allocates |
| C's shape | one number: `take_while` is the prefix length, `drop_while` the index the rest starts at — the same number, named twice, because the call site reads differently |
| cost | O(k) predicate calls where k is the prefix; no allocation in any port |

**The two ports qualify for opposite reasons.** Go has neither function and no lazy
sequence idiom for them, so the loop is written by hand each time and usually
returns a copy. JavaScript's fold is `findIndex` plus `slice` — correct, but it
copies the whole tail and evaluates the predicate on the elements it is about to
throw away; the corpus row's own comment says "eager".

## `rotate`

Move the first `k` elements to the back, **in place**. A negative `k` rotates the
other way; `k` is taken modulo the length, so a caller may pass any integer.

| Language | Call |
|---|---|
| C | `morfo_rotate(v, n, k)` |
| JavaScript | `rotate(values, k)` → `values` |
| TypeScript | `rotate<T>(values: T[], k: number): T[]` |
| C++ | *(omitted — `std::ranges::rotate`)* |
| Go | *(omitted — `slices.Concat(vs[k:], vs[:k])`)* |
| Rust | *(omitted — `slice::rotate_left`)* |
| Java | *(omitted — `Collections.rotate`)* |
| C# | *(omitted — `Skip(k).Concat(Take(k))`)* |
| Python | *(omitted — `collections.deque.rotate`)* |
| Ruby | *(omitted — `Array#rotate`)* |

| Concern | Decision |
|---|---|
| direction | positive `k` is a **left** rotation — `rotate([1,2,3,4], 1)` is `[2,3,4,1]`, matching `rotate_left`, `Collections.rotate`'s negative and Ruby's `rotate` |
| `k` out of range | reduced modulo the length, negatives included; never an error |
| empty input | unchanged |
| space | O(1) — the three-reversal rotation, not a copy |
| cost | O(n) |

**JS and TS qualify for `arr.push(...arr.splice(0, k))`**, which spreads the moved
elements through the argument list: on a large array that is a stack overflow, and
the fold reads as a trick rather than an operation.

## `chunk` and `windows`

Consecutive runs of a fixed size. `chunk` cuts the sequence into blocks that do not
overlap — the last one short if the length does not divide. `windows` slides by one,
so every run has exactly `n` elements and there are `len - n + 1` of them.

| Language | `chunk` | `windows` |
|---|---|---|
| C# | *(omitted — `Chunk`)* | `Windows(values, n)` → `IEnumerable<T[]>` |
| Go | *(omitted — `slices.Chunk`)* | `Windows[S ~[]E, E any](vs S, n int) iter.Seq[S]` — subslices |
| JavaScript | `chunk(values, n)` | `windows(values, n)` |
| TypeScript | `chunk<T>(values: readonly T[], n: number): Generator<T[]>` | `windows<T>(…)` |
| C++ | *(omitted — `views::chunk`, `views::slide`)* | *(omitted — same)* |
| Java | *(omitted — `Gatherers.windowFixed`)* | *(omitted — `Gatherers.windowSliding`)* |
| Rust | *(omitted — `slice::chunks`, `slice::windows`)* | *(omitted — same)* |
| Python | *(omitted — `itertools.batched`)* | *(omitted — `itertools.pairwise` for n=2; no general form)* |
| Ruby | *(omitted — `each_slice`)* | *(omitted — `each_cons`)* |
| C | *(deferred — no container to hand back)* | *(deferred — same)* |

| Concern | Decision |
|---|---|
| `n < 1` | an error in every port |
| `n` greater than the length | `chunk` yields one short block; `windows` yields nothing |
| empty input | both yield nothing |
| overlap | none in `chunk`, `n - 1` in `windows` |
| aliasing | Go's windows are **views into the caller's array**, so writing through one is visible in the others; JS/TS yield fresh arrays. Go's are capped to three indices, so an `append` to a window allocates rather than overwriting the element after it |
| cost | O(n) per item; lazy in every port that has a lazy sequence |

**Python's `windows` is left out even though `itertools` has no general form**,
because `pairwise` covers the case that occurs, and the port has no other sequence
function to sit beside. It is the weakest omission in this file and may be
reopened.

## `unique`, with a key

`unique(values, key)` is the existing adjacent deduplication, comparing `key(x)`
rather than `x`. The contract is unchanged: adjacent runs collapse to their first
element, so it is a full deduplication on input sorted by that key, and `sort`
first otherwise.

| Language | Call |
|---|---|
| C | `morfo_unique_by(v, n, key)` → the new length |
| Java | `Sequences.uniqueBy(values, key)` |
| JavaScript | `uniqueBy(values, key)` |
| TypeScript | `uniqueBy<T, K>(values: T[], key: (value: T) => K): T[]` |
| Python | `unique_by(values, key)` |
| C++ | *(omitted — `std::ranges::unique(v, eq)` plus the erase morfo already wraps)* |
| Go | *(omitted — `slices.CompactFunc`)* |
| Rust | *(omitted — `Vec::dedup_by_key`)* |
| C# | *(omitted — `DistinctBy`)* |
| Ruby | *(omitted — `uniq! { }`)* |

| Concern | Decision |
|---|---|
| which survives | the **first** of each adjacent run |
| key equality | the host's own on the key's type — SameValueZero in JS and TS, the rule `count`, `counter` and `Map` already follow there, so a `NaN` key folds and `0`/`-0` are one key. A port must not answer this one way in `count` and another in `unique_by` |
| adjacent, not distinct | stated again because four of the five ports' folds do *distinct*-by-key over unsorted input — a different operation, and one whose cost is a hash map |
| in place | C, JS/TS and Python modify the caller's sequence and return it; Java returns a new `List`, having none to modify in place |
| cost | O(n) key calls, O(1) space |

**Why not distinct-by-key.** `[...new Map(values.map(x => [key(x), x])).values()]`
keeps the *last* of each group, allocates a map and an array of pairs, and returns a
new array — three surprises for one call. Where a caller really wants
distinct-by-key over unsorted input, the host's own spelling is the honest one; what
morfo adds is the sorted-input case, which is the one that costs nothing.

## `shuffle` and `sample`

`shuffle` puts the sequence in a uniformly random order, in place. `sample` returns
`k` elements chosen without replacement, leaving the input alone.

| Language | `shuffle` | `sample` |
|---|---|---|
| C | `morfo_shuffle(v, n)` | `morfo_sample(v, n, out, k)` — fills a caller's buffer |
| C# | *(omitted — `Random.Shared.Shuffle`)* | `Sample(values, k)` → `T[]` |
| Java | *(omitted — `Collections.shuffle`)* | `Sequences.sample(values, k)` → `List<T>` |
| JavaScript | `shuffle(values)` → `values` | `sample(values, k)` → `T[]` |
| TypeScript | `shuffle<T>(values: T[]): T[]` | `sample<T>(values: readonly T[], k: number): T[]` |
| C++ | *(omitted — `std::ranges::shuffle`, `std::ranges::sample`)* | *(omitted — same)* |
| Go | *(omitted — `rand.Shuffle`)* | *(omitted — `rand.Perm`)* |
| Rust | *(omitted — `SliceRandom::shuffle`, `sample`)* | *(omitted — same)* |
| Python | *(omitted — `random.shuffle`, `random.sample`)* | *(omitted — same)* |
| Ruby | *(omitted — `shuffle!`, `sample(k)`)* | *(omitted — same)* |

| Concern | Decision |
|---|---|
| distribution | uniform over permutations — Fisher–Yates, back to front |
| randomness | the host's own default generator; no seeding parameter, and **not** suitable where unpredictability matters |
| `k` out of range | `k < 0` or `k > n` is an error; `k == 0` gives an empty result |
| `sample` and the input | the input is never reordered — this is what separates it from the shuffle-then-slice fold |
| the sample's own order | unspecified, and it differs by port: draw order in most of them — a sample is a set of k elements, and `random.sample` says the same — but **input order in C**, whose one-pass selection never shuffles. Sort it, or don't read anything into it |
| cost | `shuffle` O(n) swaps, no allocation; `sample` O(k) time and space. Reaching O(k) *without* touching the input costs a sparse Fisher–Yates — a map of moved indices beside the result — so it is two allocations, not one, in the ports that need it. C takes the other trade: Knuth's selection sampling, one pass over the input, O(n) time and **no allocation at all**, since "no allocation" and "input untouched" are both promises the C port already makes |

**`rand() % (i + 1)` is the C fold's bug**, and the reason C qualifies: it is biased
toward the low indices whenever `RAND_MAX + 1` is not a multiple of `i + 1`. JS's
`Math.floor(Math.random() * (i + 1))` is not biased in the same way, but is four
lines that must be written back-to-front to be correct — the forward version is a
classic wrong shuffle.

**Java and C# qualify for `sample` only.** Both shuffle the whole collection and
slice `k` off it, which reorders the caller's data as a side effect and costs O(n)
where O(k) is available.

## `get_or`

The value for a key, or a fallback — in **one** probe of the map, and correct when
the stored value is itself the type's zero, empty or `null`.

| Language | Call |
|---|---|
| Go | `GetOr[M ~map[K]V, K comparable, V any](m M, key K, fallback V) V` |
| Rust | `get_or<K, Q, V, S>(m: &HashMap<K, V, S>, key: &Q, fallback: V) -> V` — `K: Borrow<Q>`, `V: Clone`, so a `HashMap<String, _>` is probed with a `&str` and a `Vec` value needs no `Copy` |
| JavaScript | `getOr(map, key, fallback)` |
| TypeScript | `getOr<K, V>(map: ReadonlyMap<K, V>, key: K, fallback: V): V` |
| Java | *(omitted — `Map.getOrDefault`)* |
| C# | *(omitted — `CollectionExtensions.GetValueOrDefault`)* |
| Python | *(omitted — `dict.get(key, fallback)`)* |
| Ruby | *(omitted — `Hash#fetch(key, fallback)`)* |
| C++ | *(omitted — `std::optional`-returning `at` accepted for C++26 as P3091)* |
| C | *(deferred — no stdlib hash map)* |

| Concern | Decision |
|---|---|
| a stored falsy value | **returned**, never replaced — `getOr(m, k, 7)` on a stored `0`, `""` or `null` gives that value back |
| probes | one; `contains` followed by `at` is two lookups and two hashes. JS and TS pay a second only for a key stored as `undefined`, which is the one value a `Map.get` miss and a hit cannot be told apart by |
| the map | never modified — this is not `setdefault` |
| missing key | the fallback, evaluated by the caller like any argument |
| cost | O(1) expected |

**JavaScript and TypeScript are admitted for a wrong answer.** `m.get(key) ??
fallback` returns the fallback for a key stored with the value `null` or
`undefined` — a bug that only shows up with the data that has one. Rust's
`m.get(&key).copied().unwrap_or(fallback)` is correct and three calls long; Go's is
the two-line comma-ok dance, which cannot be an expression at all and so cannot be
passed anywhere.

**C++ is omitted rather than admitted** because P3091 is accepted: the language is
getting an answer, and a morfo function would outlive it by one release.

## `distinct`

Every duplicate removed, wherever it sits, keeping the **first** occurrence of each
value in the input's own order: `1 2 1 1 3` gives `1 2 3`. The order-preserving
counterpart of [`unique`](#unique), which only merges neighbours; the two are kept
apart under two names because the hosts keep them apart too — Java's and C#'s
`distinct` against `std::unique`, `slices.Compact` and `Vec::dedup`.

| Language | Call | Result |
|---|---|---|
| C | `morfo_distinct(v, n)` → `size_t` | in place: the new length, the kept elements first and in order |
| C++ | `distinct(range)` → `std::vector<std::ranges::range_value_t<R>>` | a new vector |
| Go | `Distinct[S ~[]E, E comparable](s S) S` | a new slice |
| Rust | `distinct<T, I>(values: I) -> Vec<T>` — `I: IntoIterator<Item = T>`, `T: Eq + Hash + Clone` | a new vector |
| Python | `distinct(values: Iterable[T]) -> list[T]` | a new list |
| Java | *(omitted — `stream().distinct()`)* | |
| C# | *(omitted — `Enumerable.Distinct`)* | |
| JavaScript | *(omitted — `[...new Set(values)]`)* | |
| TypeScript | *(omitted — same)* | |
| Ruby | *(omitted — `Array#uniq`)* | |

| Concern | Decision |
|---|---|
| which copy is kept | the **first**, so the result is the input with every later repeat struck out |
| sameness | the host's own: `==` and hashing in Go, Rust, C++ and Python; `==` in C. A NaN is never equal to another NaN, so in Go every NaN stays; Python's sets check identity before `==`, so one NaN object listed twice is kept once while two distinct NaN objects both stay. Python keeps `1` and drops a later `1.0`, as `dict.fromkeys` does |
| the input | never modified, except in C, which has no allocation of its own to hand back |
| empty input | an empty result (C: `0`) |
| Python's elements | must be hashable — the price of O(n); an unhashable element raises `TypeError` rather than falling back to a quadratic scan |
| cost | O(n) expected with one hash set, in Go, Rust, C++ and Python. C has no hash set and pays O(n log n): it sorts an index array by value, keeps the first index of each run, and compacts — one allocation of `n` indices, freed before it returns |

**Every port that qualifies writes a seen-set by hand today.** Go's is a `map[T]bool`
inside `slices.DeleteFunc`, Rust's a `HashSet` inside `retain`, C++'s a
`std::unordered_set` beside a second vector; Python's idiom, `list(dict.fromkeys(xs))`,
is short but reads as a trick about dictionary ordering rather than the operation.
The corpus's other workaround, sort then `unique`, answers a different question: the
result comes back sorted, not in the input's order.

**Why not reuse the name `unique`.** In C++, Go and Rust `unique`/`Compact`/`dedup`
already means adjacent, and morfo's own `unique` follows them. `distinct` is the
name the two hosts that ship this exact operation give it.

## `group_by`

The elements of a sequence gathered by a key: a map from each key to the list of the
elements that produced it, each list in the input's own order.

| Language | Call | Result |
|---|---|---|
| C++ | `group_by(range, key)`, `group_by<Map>(range, key)` | `std::unordered_map<K, std::vector<T>>` by default, any map named, as `counter<Map>` |
| Go | `GroupBy[S ~[]E, E any, K comparable](s S, key func(E) K) map[K][]E` | a map |
| Rust | `group_by<T, K, I, F>(values: I, key: F) -> HashMap<K, Vec<T>>` — `F: FnMut(&T) -> K`, `K: Eq + Hash` | a map |
| Python | `group_by(values: Iterable[T], key: Callable[[T], K]) -> dict[K, list[T]]` | a dict, keys in first-seen order |
| Java | *(omitted — `Collectors.groupingBy`)* | |
| C# | *(omitted — `ToLookup`, `GroupBy`)* | |
| JavaScript | *(omitted — `Map.groupBy`)* | |
| TypeScript | *(omitted — same)* | |
| Ruby | *(omitted — `Enumerable#group_by`)* | |
| C | *(deferred — no map and no closures; see below)* | |

| Concern | Decision |
|---|---|
| order within a group | the input's order — a group is the input filtered by its key |
| order of the groups | whatever the returned map gives: unordered in Go, Rust and C++'s default; first-seen in Python, whose `dict` keeps insertion order. C++ takes `std::map` as `Map` for sorted keys |
| key calls | exactly one per element |
| empty input | an empty map |
| cost | O(n) expected, one hash per element |

**Python's name stands beside `itertools.groupby` on purpose, and the difference is
the reason it qualifies.** `itertools.groupby` groups **consecutive runs**: on
unsorted input the same key comes back as several groups, and its groups are
iterators that go empty once the next group is read. Both are traps the corpus
records. The page-level idiom, `defaultdict(list)` and a loop, is three statements
for an operation with a name.

**Go, Rust and C++ write the map and the loop by hand**, and Rust's version is the
`entry(k).or_default().push(x)` dance. It is the sibling of `counter`, which the
same ports already have: `counter` keeps how many, `group_by` keeps which.

**C is deferred.** `counter` is in the C port because it can return a sorted array of
`{value, count}` pairs; `group_by` cannot, because its key is computed by a function
of the caller's and C's `_Generic` cannot dispatch on the type a function pointer
returns. A C port would need a key type fixed per arm and an array of arrays to free,
which is more commitment than the operation is worth to a C reader.

## `nth_element`

Rearranges a sequence in place so that position `k` holds the element a full sort
would put there, with nothing greater before it and nothing smaller after it, and
returns that element. The median is `nth_element(v, n / 2)`.

| Language | Call |
|---|---|
| C | `morfo_nth_element(v, n, k)` → the element type |
| Go | `NthElement[S ~[]E, E cmp.Ordered](s S, k int) E` |
| Java | `Sequences.nthElement(values, k)` — `List<T extends Comparable<? super T>>`, `int[]`, `long[]` and `double[]` arms, as `isSorted` has |
| JavaScript | `nthElement(values, k)` — an array |
| TypeScript | `nthElement<T>(values: T[], k: number): T` |
| Python | `nth_element(values: list[T], k: int) -> T` |
| Ruby | `Morfo.nth_element(values, k)` |
| C++ | *(omitted — `std::ranges::nth_element`)* |
| Rust | *(omitted — `slice::select_nth_unstable`)* |
| C# | *(omitted — `Order().ElementAt(k)`, which .NET runs as a quickselect)* |

| Concern | Decision |
|---|---|
| ordering | the host's own `<` (`compareTo` for Java's object arm and `Double.compare` for its `double[]` arm, as `Arrays.sort` orders; `<=>` in Ruby), never JavaScript's default string comparison |
| `k` | **precondition `0 <= k < n`**; outside it, the port's own out-of-range error (Go panics, Java and Python raise, C's is undefined) |
| the two sides | each in no particular order — that is what makes it cheaper than a sort |
| stability | none, as in every host's `nth_element` |
| NaN | by the port's ordering. Go's is `cmp.Less`, `slices.Sort`'s own, which puts a NaN before every number, and Java's is `Double.compare`, which puts it after every number: in those two the answer is the one a sort gives. Ruby raises `ArgumentError`, as `Array#sort` does, the `<=>` of a NaN being `nil`. In C, Python, JavaScript and TypeScript `<` gives a NaN no place: which element is answered and where the NaN ends up are unspecified, and the call still returns with the array holding the elements it was given |
| algorithm | introselect: quickselect with a median-of-three pivot, falling back to sorting the remaining range once the recursion passes `2 log₂ n` levels |
| cost | O(n) comparisons on average, O(n log n) in the worst case; O(1) extra space outside the fallback, which may copy the range it sorts where the host's sort does (Python, Ruby) |

**Every port that qualifies sorts the whole sequence to read one position**, O(n log n)
for an O(n) question. Java's `Collections.sort`, JavaScript's
`sort((a, b) => a - b)`, Python's `sort()` and Ruby's `sort!` are the corpus's
workarounds; Python's `heapq.nsmallest(k + 1, values)[-1]` is O(n log k) and builds a
list. C++ and Rust ship the operation, and C# ships a route to the value: LINQ runs
`Order().ElementAt(k)` as a quickselect without sorting.

Ruby's `Array#sort` runs in C and compares Integers, Floats and Strings without a
method call, so on a short array of those the O(n log n) is the faster of the two:
`Morfo.nth_element` sorts a range of Integers under 16,384, of Strings under 4,096 and
of Floats under 1,024, and selects past that, where it wins (a million Integers in
46 ms against 78 ms for `sort![k]`, Ruby 4.0 without YJIT). The bound is a constant,
so the cost row holds.

## `merge`

Two sequences **already sorted ascending**, merged into one sorted sequence in O(n + m),
without sorting again.

| Language | Call | Result |
|---|---|---|
| C | `morfo_merge(a, n, b, m, out)` → `size_t` | fills a caller's buffer of `n + m`, returns `n + m` |
| Go | `Merge[S ~[]E, E cmp.Ordered](a, b S) S` | a new slice |
| Rust | `merge<T: Ord, A, B>(a: A, b: B) -> Vec<T>` — `A`, `B: IntoIterator<Item = T>` | a new vector |
| Java | `Sequences.merge(a, b)` — `List<T extends Comparable<? super T>>`, `int[]`, `long[]` and `double[]` arms | a new list or array |
| C# | `Merge<T>(this IEnumerable<T> a, IEnumerable<T> b)` where `T : IComparable<T>` | a lazy `IEnumerable<T>` |
| JavaScript | `merge(a, b)` | a new array |
| TypeScript | `merge<T>(a: Iterable<T>, b: Iterable<T>): T[]` | a new array |
| Ruby | `Morfo.merge(a, b)` | a new array |
| C++ | *(omitted — `std::ranges::merge`)* | |
| Python | *(omitted — `heapq.merge`)* | |

| Concern | Decision |
|---|---|
| precondition | both sorted ascending; unsorted input gives an unspecified order, never a crash |
| ties | stable: of two equal elements, the one from `a` comes first, as `std::merge` does |
| ordering | the host's own `<` (`compareTo`, `<=>`); Java's `double[]` arm and Go use the order their own sort uses (`Double.compare`, `cmp.Less`), which places NaN |
| the inputs | never modified |
| cost | O(n + m) comparisons; O(n + m) space for the result |

**Every port that qualifies concatenates and sorts again**: `slices.Concat` then
`slices.Sort`, `Stream.concat(…).sorted()`, `Concat(…).Order()`,
`arr.concat(other).sort((a, b) => a - b)`, `(a + b).sort` — O((n + m) log (n + m)) for a
linear job, and in JavaScript one forgotten comparator away from sorting numbers as text.
Rust's row is the itertools crate; its standard library has no merge.

In Ruby without YJIT the linear job is not always the faster one: `(a + b).sort`
compares Integers in C, and beats `Morfo.merge` on short arrays of them, 1.4 times at
a thousand a side. The two are level at ten thousand, and `merge` wins from there
(59 ms against 89 ms at a million) and at every length on Floats, Strings and elements
with a `<=>` of their own. `merge` cannot hand short arrays to `sort`, as
`nth_element` does: `sort` is not stable.

## `smallest` and `largest`

The `k` smallest elements, in ascending order, and the `k` largest, in descending order —
the top of a ranking without sorting the rest.

| Language | `smallest` | `largest` |
|---|---|---|
| C | `morfo_smallest(v, n, k, out)` → `size_t` | `morfo_largest(v, n, k, out)` → `size_t` — fill a caller's buffer of `k` |
| Go | `Smallest[S ~[]E, E cmp.Ordered](s S, k int) S` | `Largest[…](s S, k int) S` |
| Rust | `smallest<T: Ord + Clone>(values: &[T], k: usize) -> Vec<T>` | `largest<…>(…) -> Vec<T>` |
| Java | `Sequences.smallest(values, k)` — `List<T extends Comparable<? super T>>`, `int[]`, `long[]`, `double[]` arms | `Sequences.largest(values, k)` |
| JavaScript | `smallest(values, k)` | `largest(values, k)` |
| TypeScript | `smallest<T>(values: Iterable<T>, k: number): T[]` | `largest<T>(…): T[]` |
| C++ | *(omitted — `std::ranges::partial_sort_copy`)* | *(omitted — same)* |
| C# | *(omitted — `Order().Take(k)`, which .NET runs as a partial sort)* | *(omitted — `OrderDescending().Take(k)`)* |
| Python | *(omitted — `heapq.nsmallest`)* | *(omitted — `heapq.nlargest`)* |
| Ruby | *(omitted — `min(k)`)* | *(omitted — `max(k)`)* |

| Concern | Decision |
|---|---|
| order of the result | sorted: ascending for `smallest`, descending for `largest`, as `nsmallest`/`nlargest` and Ruby's `min(k)`/`max(k)` give |
| `k` | `k < 0` is an error; `k >= n` gives every element, sorted — Python's and Ruby's answer, not an error |
| ties | which of several equal elements at the boundary is kept is unspecified |
| the input | never modified; the selection runs on a copy |
| algorithm | a copy, `nth_element` on it at `k`, then a sort of the first `k` |
| cost | O(n + k log k) on average; O(n) space for the copy |

**Every port that qualifies sorts the whole sequence and keeps a prefix**, O(n log n)
where the question needs O(n + k log k). Rust spells the fast version as two calls,
`select_nth_unstable` then `sort_unstable` of the prefix, which is the algorithm written
out at the call site.

## `chunk_by`

The sequence cut into its **runs**: consecutive elements stay together while a predicate
holds for each neighbouring pair. `1 1 2 3 3` with equality gives `[1 1] [2] [3 3]`.
The run-by-run counterpart of [`group_by`](#group_by), which gathers by key across the
whole sequence.

| Language | Call | Result |
|---|---|---|
| C | `morfo_chunk_by(v, n, same, starts)` → `size_t` | the number of runs, writing each run's first index into a caller's `starts` of `n` |
| Go | `ChunkBy[S ~[]E, E any](s S, same func(a, b E) bool) iter.Seq[S]` | subslices, lazily, as `slices.Chunk` yields them |
| Java | `Sequences.chunkBy(values, same)` — `Iterable<? extends T>`, `BiPredicate<? super T, ? super T>` | `List<List<T>>` |
| C# | `ChunkBy<T>(this IEnumerable<T> values, Func<T, T, bool> same)` | a lazy `IEnumerable<T[]>` |
| JavaScript | `chunkBy(values, same)` | a generator of arrays, as `chunk` is |
| TypeScript | `chunkBy<T>(values: Iterable<T>, same: (a: T, b: T) => boolean): Generator<T[]>` | |
| Rust | *(omitted — `slice::chunk_by`)* | |
| C++ | *(omitted — `views::chunk_by`)* | |
| Python | *(omitted — `itertools.groupby`)* | |
| Ruby | *(omitted — `chunk_while`)* | |

| Concern | Decision |
|---|---|
| the predicate | **binary**, on two neighbours, as Rust's and C++'s `chunk_by` take it — the two hosts that ship the name. A key is the common case and spells `same(a, b) == key(a) == key(b)` |
| predicate calls | `n - 1`, once per neighbouring pair |
| empty input | no runs (C: `0`) |
| order | the input's, within and across runs |
| cost | O(n) |

**Every port that qualifies writes the loop**: a list of runs, the last one looked up,
a new run opened when the neighbour differs — ten lines in Java, C# and JavaScript, and
the easiest place on the page to drop the final run.

## `zip_longest`

Two sequences paired element by element **until the longer one ends**, the shorter side
filled with a value the caller gives.

| Language | Call | Result |
|---|---|---|
| Go | `ZipLongest[S ~[]E, E any](a, b S, fill E) [][2]E` | pairs as two-element arrays |
| Rust | `zip_longest<T: Clone, A, B>(a: A, b: B, fill: T) -> Vec<(T, T)>` | |
| C++ | `zip_longest(a, b, fill)` → `std::vector<std::pair<T, T>>` | |
| Java | `Sequences.zipLongest(a, b, fill)` → `List<Sequences.Pair<T>>` | a record with `first()` and `second()`, which may hold `null` |
| C# | `ZipLongest<T>(this IEnumerable<T> a, IEnumerable<T> b, T fill)` | a lazy `IEnumerable<(T First, T Second)>` |
| JavaScript | `zipLongest(a, b, fill)` — `fill` defaults to `undefined` | an array of `[x, y]` |
| TypeScript | `zipLongest<T>(a: Iterable<T>, b: Iterable<T>, fill: T): [T, T][]`, and without `fill` `[T \| undefined, T \| undefined][]` | |
| Ruby | `Morfo.zip_longest(a, b, fill = nil)` | an array of pairs |
| Python | *(omitted — `itertools.zip_longest`)* | |
| C | *(deferred — no pair to hand back; the caller's own loop to the longer length is the idiom)* | |

| Concern | Decision |
|---|---|
| element types | **one** `T` for both sides and the fill — the case every page of the corpus has, and what lets the typed hosts answer without an `Option` per element |
| length | the longer of the two |
| both empty | an empty result |
| cost | O(max(n, m)) |

**Eight of the ten have nothing.** JavaScript and Ruby build it from an index up to the
longer length, reading past the end of the shorter array on purpose; the typed hosts have
no route that does not write that loop.

## `choice`

One element of a sequence, chosen uniformly at random.

| Language | Call |
|---|---|
| C | `morfo_choice(v, n)` → the element type |
| JavaScript | `choice(values)` |
| TypeScript | `choice<T>(values: readonly T[]): T` |
| Go | *(omitted — `vs[rand.IntN(len(vs))]`)* |
| Rust | *(omitted — `SliceRandom::choose`)* |
| C++ | *(omitted — `std::ranges::sample` of one)* |
| Java | *(omitted — `values.get(rng.nextInt(values.size()))`)* |
| C# | *(omitted — `values[Random.Shared.Next(values.Length)]`)* |
| Python | *(omitted — `random.choice`)* |
| Ruby | *(omitted — `Array#sample`)* |

| Concern | Decision |
|---|---|
| distribution | uniform over the positions |
| randomness | the host's default generator, as `shuffle` and `sample` use; not for anything that must be unpredictable |
| empty input | an error: C's precondition `n > 0`, JavaScript's `RangeError` |
| cost | O(1) |

**C qualifies for `arr[rand() % n]`**, which favours the low indices whenever
`RAND_MAX + 1` is not a multiple of `n` — the same bias `shuffle` is admitted for.
**JavaScript and TypeScript** spell `arr[Math.floor(Math.random() * arr.length)]`, one
dropped `floor` from an `undefined`. Go, Java and C# index with an unbiased draw in one
expression and stay out.
