# Module: `math`

Numeric operations the host's own math is missing. Reads no input — compose it with
[`io.input`](io-input.md).

Mostly folds over an already-materialized collection of numbers: `sum`, the
comparison folds `max` and `min`, their keyed forms `max_by` and `min_by` and the
two at once, `minmax`, and the divisibility folds `gcd` and `lcm`. The scalar
operations are here on the same ground: `abs` (Go only), `idiv` (JavaScript and
TypeScript only), `sign`, the saturating arithmetic `saturating_add` and
`saturating_sub`, the bit counts `popcount`, `trailing_zeros` and `bit_width`, integer
exponentiation, `pow` (Go only), modular exponentiation, `mod_pow`, and a random
integer, `random_int`.

**The inclusion rule.** A port implements a function here only when its own stdlib
has no route to it, or has one that is worth trading for a cleaner call site, or has
one that does not reach these semantics. That is why every parity table below is
mostly omissions — they are deliberate, not gaps.

## `sum` — signature parity

Implemented in Go, C, C++, Java, JavaScript and TypeScript. Omitted in C#
(`Enumerable.Sum`), Rust (`Iterator::sum`), Python (`sum`) and Ruby
(`Enumerable#sum`).

| Concern | Go | C | C++ | Java | JavaScript | TypeScript |
|---|---|---|---|---|---|---|
| call | `Sum[T Number](vs []T) T` | `morfo_sum(v, n)` | `sum(range)` | `Sum.ofInts/ofLongs/ofFloats/ofDoubles(values)` | `sum(values)` | `sum<T extends number>(values: Iterable<T>): T` |
| dispatch | generic | `_Generic` on the pointer type | `input_range` over a hand-written `number` concept | one name per type, array and boxed overload each — eight methods | — | — |
| result type | element type | **widened** — `long long` for integers, `double` for floats | element type | element type | number | element type |
| empty input | zero | zero | zero | zero | 0 | 0 |

Go also has `SumSeq[T Number](iter.Seq[T]) T` — same contract, over a lazy
sequence. Go has no fold over `iter.Seq` at all, so `SumSeq(maps.Values(m))` is not
a second spelling of `Sum(vs)`; it is the shape with no stdlib route.

Integers are a left fold with a zero-initialized accumulator. **Floats are summed
exactly in every port that has `sum`**: the result is the true sum rounded once, so
`0.1`, `0.2` and `0.3` sum to `0.6`, where a plain loop gives `0.6000000000000001`.
The method is Shewchuk's expansion, the one Python's `math.fsum` uses: the running
total is kept as non-overlapping floats, whose sum is its exact value.

| Concern | Decision |
|---|---|
| integers | unchanged by any of this: a left fold, with the overflow rule of the table above |
| `float` (Go's `float32`, C++'s and Java's `float`) | summed in `double` and rounded once to `float`: the `double` is rounded to odd first — where something is left below it and its last bit is even, it moves one step toward the true value — so the second rounding cannot go wrong beside the midpoint of two floats. C's float arm returns `double` |
| an infinity or a NaN among the values | the answer a plain loop gives |
| nothing but negative zeros | `-0.0`, in C, C++, Go, Java, JavaScript and TypeScript: the true sum of `-0.0` and `-0.0` under IEEE 754, and what `Math.sumPrecise` gives. A plain loop from a `0.0` seed gives `0.0`. An empty sum is `0.0` |
| a total past the type's range | an infinity, as a plain loop gives, even if later values would have brought it back; `Math.sumPrecise` and exact arithmetic would not stop there |
| space | C holds the partials in a fixed array on the stack, non-overlapping doubles being bounded by the bit positions a double reaches; the other ports grow a list, which stays a few elements long in practice |
| cost | slower than a plain loop, about seven times on a million fractions in JavaScript (28 ms against 4). JavaScript's whole numbers stay on a plain addition while they are safe integers, at about the plain loop's speed |

Whoever needs the last bit of speed from a numeric loop writes the loop. `sum` is the
call a reader expects to be right.

**C# and Rust keep their own `Sum`** and the port has none, so a float sum there is
still the host's plain fold; bringing them under this contract would mean a `sum` in
those two ports for floats alone, which has not been decided.

**Why each port qualifies.** Go and C have no fold primitive at all, and hand-write
a loop every time; Java's `float` joins them, since the JDK ships `IntStream`,
`LongStream` and `DoubleStream` but no `FloatStream`. C++, JavaScript and TypeScript
do have one (`fold_left`, `reduce`) and are admitted for the call site: `sum(vs)`
against `std::ranges::fold_left(vs, 0, std::plus<>{})` is three fewer things to
spell for an operation that has a name. Java's `int`/`long` are the weakest case —
`Arrays.stream(a).sum()` is barely longer — and exist mainly for symmetry with the
other two overloads and with `readLn*`.

**C widens, the others do not.** `morfo_sum_int` returns `long long`, so summing a
large `int` array cannot overflow; `morfo::sum` and Go's `Sum` return the element
type and can. Each port matches its own language's convention rather than a shared
fiction: C's `_Generic` can name a wider return type per arm, while a C++ or Go
generic would have to invent one.

## `max` and `min` — signature parity

Two shapes: over an array, and over separate values. C needs both and cannot serve
them under one name.

| Language | Array form | Scalar form |
|---|---|---|
| C | `morfo_max(v, n)`, `morfo_min(v, n)` | `morfo_max_of(…)`, `morfo_min_of(…)` |
| JavaScript | `max(values)`, `min(values)` — any `Iterable` | *(omitted — `Math.max(a, b, c)`)* |
| TypeScript | `max(values)`, `min(values)` | *(omitted — same)* |
| Go | *(omitted — `slices.Max`/`Min`)*; `MaxSeq`/`MinSeq` over `iter.Seq` | *(omitted — the builtins)* |
| C++ | *(omitted — `std::ranges::max`/`min`)* | *(omitted — `std::max({a, b, c})`)* |
| Rust | *(omitted — `Iterator::max`/`min`)* | *(omitted — `Ord::max`, `f64::max`)* |
| Python | *(omitted — the builtins)* | *(omitted)* |
| Ruby | *(omitted — `Enumerable#max`/`#min`)* | *(omitted)* |
| C# | *(omitted — `Enumerable.Max`/`Min`)* | *(omitted — `Math.Max`, binary only)* |
| Java | *(omitted — `IntStream.max`, `Collections.max`)* | *(omitted — `Math.max`, binary only)* |

| Concern | Array form | Scalar form |
|---|---|---|
| result type | the element type — not widened, unlike `sum` | the type of the **first** argument |
| empty input | **precondition: `n > 0`** | cannot arise |
| arity | any `n` | 2 to 8 |
| cost | O(n), one call | inlined — one compare per argument |
| extra space | O(1); the array is neither copied nor written | none |
| ties | the earliest of the equal elements wins | same |

**JavaScript and TypeScript are admitted for a route that crashes.** `Math.max(...arr)`
spreads the array into argument positions and throws `RangeError` past roughly
10⁵ elements — a size contest inputs reach. `max(values)` loops instead, so any
length works, and it accepts any iterable rather than only an array.

**Empty input is morfo's only precondition.** Everything else in the library is
total. The maximum of no elements is not a number, and C has no `Option`, exception
or `nil` to return instead. Both alternatives were rejected for charging the empty
case to every other call: a sentinel (`INT_MIN`) is indistinguishable from an array
that genuinely contains it, and a success flag plus an out-parameter moves the
result out of the expression. `std::ranges::max` and `slices.Max` treat it the same
way.

**NaN follows C's `>`.** NaN compares greater and smaller than nothing, so it is
never selected — except from `v[0]`, which seeds the accumulator without a
comparison. `{NaN, 1.0, 2.0}` gives NaN; `{1.0, NaN, 2.0}` gives 2. Go's
`slices.Max` propagates NaN from any position instead; nothing depends on the two
agreeing, since Go omits this function.

`fmax`/`fmin` would give that other convention but live in libm, which would put
`-lm` on the link line of every consumer of what otherwise looks like a plain
header.

**The scalar form needs a second name because C has no overloading.**
`morfo_max(v, n)` and `morfo_max_of(a, b, c)` cannot share one identifier: a
`_Generic` on the first argument could tell a pointer from a scalar, but the two
forms differ in arity as well, and a variadic macro cannot dispatch on both. Every
argument to `morfo_max_of` converts to the type of the first, so
`morfo_max_of(1, 2.5)` is `2`.

## `gcd` and `lcm` — signature parity

Folded over a collection of integers, because that is the shape call sites have.
Integers only, everywhere — divisibility is an integer notion.

| Language | Call | Where it lives |
|---|---|---|
| C++ | `gcd(range)`, `lcm(range)` | module `morfo.math` |
| C# | `values.Gcd()`, `values.Lcm()` — `int`/`long` | `Morfo.Math` |
| Java | `Gcd.ofInts/ofLongs`, `Lcm.ofInts/ofLongs` — array and boxed overloads | package `morfo.math` |
| Go | `Gcd[T Integer](vs []T) T`, `Lcm[T Integer](vs []T) T` | package `morfomath` |
| Rust | `gcd(values)`, `lcm(values)` — `impl IntoIterator`, `T: morfo::Integer` | crate root |
| JavaScript | `gcd(values)`, `lcm(values)` — any `Iterable` | `src/gcd.js`, `src/lcm.js` |
| TypeScript | `gcd(values)`, `lcm(values)` | `src/gcd.ts`, `src/lcm.ts` |
| C | `morfo_gcd(v, n)`, `morfo_lcm(v, n)` — `int`/`long`/`long long` | `morfo/gcd.h`, `morfo/lcm.h` |
| Python | *(omitted — `math.gcd(*a)`, `math.lcm(*a)`)* | — |
| Ruby | *(omitted — `a.reduce(:gcd)`)* | — |

| Concern | Decision |
|---|---|
| empty input | `gcd` gives 0, `lcm` gives 1 — each fold's identity, matching Python with no arguments |
| zero elements | `gcd(0, x) = x`; any 0 makes `lcm` 0 |
| sign | never negative, except the signed minimum, which has no non-negative absolute and keeps its own value |
| result type | the element type; an lcm outside it wraps. A JavaScript number has no width to wrap at, so in JavaScript and TypeScript an lcm past `Number.MAX_SAFE_INTEGER` is a `RangeError`, raised once the whole input is read, since a later 0 still makes the answer 0 |
| a value that is not an integer | cannot be written in a typed port. A JavaScript number can be one: in JavaScript and TypeScript a NaN, an infinity or a fraction is a `RangeError`, and a value that is not a number a `TypeError`, thrown when the fold reaches it — Euclid's loop ends on a remainder of 0, which a NaN never gives. An integer past `Number.MAX_SAFE_INTEGER` is read as the number it is |
| overflow containment | each step divides by the gcd before multiplying (`a / g * b`), so the intermediate never exceeds the true lcm |
| input | one pass over any sequence the port accepts, stopped early where the answer is already settled |

**Both folds stop early.** `gcd` returns at the first prefix whose gcd is 1, and
`lcm` at the first 0 — nothing divides 1 but itself, and any 0 absorbs the lcm, so
no later element can move either answer. Neither changes a result; both change how
much of the input is read. That is visible only for a lazy source, where the
sequence is left part-consumed: an `input_range` in C++, an `IntoIterator` in Rust,
an `IEnumerable` in C#. JavaScript and TypeScript differ in kind rather than
degree — returning out of a `for...of` calls the iterator's `return()`, so a
generator argument is *closed*, and its remaining values are unreachable rather
than merely unread.

No stdlib counterpart does this. CPython's `math.gcd` folds every argument even
once the accumulator is 1, so this is one of the few places a morfo function is
faster than the host operation it stands next to rather than merely equal to it.

**Why eight ports.** No mainstream stdlib except Python's and Ruby's has an integer
gcd under any name: Java and C# ship it only on `BigInteger`, Go only on `big.Int`,
Rust not at all, JavaScript/TypeScript and C nowhere. This is the module's strongest
*no route* admission.

### The signed minimum

Euclid's step computes `a % b`, and at `a == T_MIN, b == -1` the divide overflows
even though the mathematical remainder is 0. Unguarded, that is a `SIGFPE` in C, a
panic in Rust, an `OverflowException` in C# that no `unchecked` context suppresses,
and — via `std::gcd`, whose precondition is that every operand's absolute value be
representable — undefined behaviour in C++. All four supply the 0 directly instead.
Go and Java define the case themselves and need no guard.

C++ therefore does **not** call `std::gcd`/`std::lcm`; the binary steps live in the
`morfo.math:common` partition, in the same shape as the C and Rust ports.

An lcm that leaves the element type is not an error — "the lcm exceeds the range, so
nothing divides it" is an ordinary, correct path — so every port wraps rather than
trapping. C and C++ route the multiply through `ckd_mul` and
`__builtin_mul_overflow` so that the wrap is defined rather than undefined
behaviour.

## `abs` — Go only

`morfomath.Abs[T Signed](v T) T`. Go is the only host whose stdlib cannot spell
this: `math.Abs` is `float64`-only and the generic proposals died, so integer call
sites either hand-write `absInt` or round-trip through `float64`. Every other
language has a working `abs`.

Semantics follow the host: the signed minimum wraps to itself, NaN stays NaN, and
`-0.0` stays `-0.0` — a comparison-based `Abs` cannot see a zero's sign. `Signed`
excludes the unsigned types, whose absolute value is themselves.

## `idiv` — JavaScript and TypeScript only

`idiv(a, b)` — the quotient with the fraction discarded. JS and TS are the only
hosts with no integer division at all; every `/` is float division, so contest code
spells `Math.trunc(a / b)` constantly. The other eight ports' `/` (or `//`) already
is the operation.

Semantics are **truncation toward zero**, not floor: `idiv(-7, 2)` is `-3` where
Python's `-7 // 2` is `-4`. Truncation is what `/` already does to integers in C,
C++, Go, Rust, Java and C#, and what `Math.trunc` — the expression being named —
already meant. The divergence from Python is documented at the function, since
Python is where a reader's `//` intuition comes from.

## Why `math`, not `numeric` or `collections`

`math` is the name eight of the ten hosts use for this area (`math`, `Math`,
`<math.h>`, `math/*`). `max`, `min`, `sum`, `gcd` and `lcm` are folds over
collections of *numbers*, and it is the numbers that decide the module — `collections`
holds the operations that work on any element type.

Namespacing keeps the collision harmless: every port reaches these through
`morfo::`/`morfo.`/`morfo_`, so `morfo/math.h` sits beside `<math.h>` the same way
`morfo/io.h` sits beside `<io.h>`.

## `sign`

`-1`, `0` or `1`, by the sign of the argument. Integers only, in every port that has
a distinction: a float `sign` would owe an answer for `-0.0` and `NaN`, and the two
hosts that qualify already have `copysign` for the float case.

| Language | Call |
|---|---|
| C | `morfo_sign(n)` — six type arms, `int` result |
| C++ | `sign(n)` → `int` |
| Go | `Sign[T Number](n T) int` |
| Python | `sign(n: int) -> int` |
| Rust | *(omitted — `i32::signum`)* |
| Java | *(omitted — `Integer.signum`)* |
| C# | *(omitted — `Math.Sign`)* |
| JavaScript | *(omitted — `Math.sign`)* |
| TypeScript | *(omitted — same)* |
| Ruby | *(omitted — `n <=> 0`)* |

| Concern | Decision |
|---|---|
| zero | `0` |
| floats | out of scope in C++ and Python, whose arms take integers. C and Go answer for them, C through its `float`/`double` arms and Go through the `Number` constraint: `-0.0` is `0`, and `NaN` is `0` as well, neither comparison holding |
| branches | none in C, C++ and Python: the implementation is `(n > 0) - (n < 0)`, which is what the hand-written folds spell. **Go cannot spell it** — there is no arithmetic on `bool` — so its `Sign` is a three-way `switch`, which the compiler renders as the same two comparisons |
| result type | `int` everywhere, not the argument's type — a sign is one of three values |
| cost | two comparisons |

**Go is admitted despite `cmp.Compare(n, 0)`**, which does give -1, 0 or 1. It is a
three-way comparison read as a sign, and golang/go's own `Sign` proposal was
**rejected**, so nothing is coming — the same story as Python, whose `math.sign`
proposal was rejected too. C and C++ have nothing at all: `std::copysign` transfers
a sign onto another value rather than reporting one, and the corpus rows for both
carry the `(n > 0) - (n < 0)` trick with a comment explaining it.

## `saturating_add` and `saturating_sub`

Addition and subtraction that **clamp** at the type's bounds instead of overflowing:
`saturating_add(INT_MAX, 1)` is `INT_MAX`. Fixed-width integers only.

| Language | Call |
|---|---|
| C | `morfo_saturating_add(a, b)`, `morfo_saturating_sub(a, b)` — six arms, the three signed widths and their unsigned counterparts; no `char`, no float |
| C# | `Saturating.SaturatingAdd(a, b)`, `.SaturatingSub(a, b)` — the member name repeats the class so that `using static Morfo.Math.Saturating;` spells the bare call, as `Coalesce.OrIfFalsy` does not need to, its class being named for the module |
| Java | `Saturating.add(a, b)`, `Saturating.sub(a, b)` |
| Go | `SaturatingAdd[T Integer](a, b T) T`, `SaturatingSub` |
| Rust | *(omitted — `i32::saturating_add`)* |
| C++ | *(omitted — `std::add_sat`, C++26)* |
| JavaScript | *(omitted — no fixed-width integer to saturate)* |
| TypeScript | *(omitted — same)* |
| Python | *(omitted — integers do not overflow)* |
| Ruby | *(omitted — same)* |

| Concern | Decision |
|---|---|
| the bounds | the argument type's own — `INT_MAX` for `int`, `Integer.MAX_VALUE`, `math.MaxInt64` |
| how overflow is detected | **before** it happens; C uses `<stdckdint.h>`'s checked arithmetic, Go compares against the bound, Java and C# widen where a wider type exists and compare where it does not |
| undefined behaviour | never — signed overflow is UB in C and C++, so detecting it after the fact is not an option the C port has |
| unsigned | supported, clamping at `0` and `UINT_MAX` |
| cost | one add and one comparison. Go pays a little more: a type parameter's bounds cannot be named, so it derives them by doubling the top bit — a handful of iterations, no allocation — before the same single comparison |

**Java and C# qualify for the widening fold.** `Math.clamp((long) a + b,
Integer.MIN_VALUE, Integer.MAX_VALUE)` is correct for `int` and has no equivalent
for `long`, which is the case where saturating arithmetic matters most: there is no
wider type to widen into. The ports implement both widths and both operations.

**JS and TS are omitted on the type, not the operation.** A JavaScript number is a
double; there is no `int32` to saturate at, and `Number.MAX_SAFE_INTEGER` is a
precision boundary rather than an overflow one.

## `popcount` and `trailing_zeros`

`popcount` counts the one bits; `trailing_zeros` counts the zero bits below the
lowest one bit. Both are single instructions on every machine this runs on, and both
are missing in exactly the ports whose numbers are not integers.

| Language | `popcount` | `trailing_zeros` |
|---|---|---|
| JavaScript | `popcount(n)` | `trailingZeros(n)` |
| TypeScript | `popcount(n: number): number` | `trailingZeros(n: number): number` |
| Python | *(omitted — `int.bit_count`)* | `trailing_zeros(n: int) -> int` |
| Ruby | *(omitted — accepted as `Integer#bit_count`, Feature #20163, merged for the December 2026 release)* | `trailing_zeros(n)` |
| C | *(omitted — `stdc_count_ones`)* | *(omitted — `stdc_trailing_zeros`)* |
| C++ | *(omitted — `std::popcount`)* | *(omitted — `std::countr_zero`)* |
| Go | *(omitted — `bits.OnesCount`)* | *(omitted — `bits.TrailingZeros`)* |
| Rust | *(omitted — `count_ones`)* | *(omitted — `trailing_zeros`)* |
| Java | *(omitted — `Integer.bitCount`)* | *(omitted — `Integer.numberOfTrailingZeros`)* |
| C# | *(omitted — `BitOperations.PopCount`)* | *(omitted — `BitOperations.TrailingZeroCount`)* |

| Concern | Decision |
|---|---|
| zero | `popcount(0)` is 0; `trailing_zeros(0)` is **the width** — 32 in JS/TS, matching `Math.clz32`'s domain — and in Python and Ruby, where integers have no width, it is an error |
| negative input | JS and TS take the low 32 bits, as every bitwise operator there does; Python and Ruby raise |
| JS's domain | `n | 0` — a non-integer or out-of-range argument is an error rather than a silent truncation |
| cost | O(1): the SWAR fold in JS/TS, `(n & -n).bit_length() - 1` in Python and Ruby |

**JavaScript and TypeScript qualify twice over.** The corpus folds are
`n.toString(2).replace(/0/g, "").length` — a string allocation to count bits — and
`31 - Math.clz32(n & -n)`, which is correct and unreadable and wrong for `0`.

**Ruby gets `trailing_zeros` but not `popcount`**, because `Integer#bit_count` is
accepted and merged (Feature #20163): shipping one would be shipping an operation
the language itself is about to have.

## `max_by` and `min_by`

The largest and smallest element **by a key or a comparator**, rather than by the
elements themselves.

| Language | Call |
|---|---|
| C | `morfo_max_by(v, n, cmp)`, `morfo_min_by(v, n, cmp)` — comparator function pointer |
| JavaScript | `maxBy(values, key)`, `minBy(values, key)` |
| TypeScript | `maxBy<T, K>(values: Iterable<T>, key: (value: T) => K): T` |
| Go | *(omitted — `slices.MaxFunc`, `slices.MinFunc`)* |
| Rust | *(omitted — `Iterator::max_by`, `max_by_key`)* |
| C++ | *(omitted — `std::ranges::max(range, cmp)`)* |
| Java | *(omitted — `Collections.max(values, cmp)`)* |
| C# | *(omitted — `MaxBy`, `MinBy`)* |
| Python | *(omitted — `max(values, key=key)`)* |
| Ruby | *(omitted — `max_by`)* |

| Concern | Decision |
|---|---|
| ties | the **first** maximum and the first minimum, so `max_by` and `min_by` over equal keys are stable |
| empty input | an error, as `max` and `min` already are in this module — there is no element to return |
| key vs comparator | JS/TS take a **key function**, following `Array.prototype.sort`'s comparator being the thing readers get wrong; C takes a comparator, having no closures to build a key from |
| key calls | once per element, not twice — the running best keeps its key |
| cost | O(n) comparisons, O(1) space |

**JS and TS qualify for `reduce((a, b) => cmp(a, b) > 0 ? a : b)`**, which is the
corpus's fold: it throws on an empty array rather than reporting one, it calls the
comparator on every pair rather than keeping a key, and it reads as a fold when the
operation has a name. C has neither `max_by` nor any way to pass a key, and its
existing `morfo_max` is value-only.

## `minmax`

The smallest and the largest element together, in **one** pass.

| Language | Call | Result |
|---|---|---|
| C | `morfo_minmax(v, n)` | a struct per type arm, `morfo_minmax_int` and its siblings, with `.min` and `.max` |
| Go | `MinMax[S ~[]E, E cmp.Ordered](s S) (E, E)` | two results |
| Rust | `minmax<T: Ord + Clone, I: IntoIterator<Item = T>>(values: I) -> Option<(T, T)>` — one clone, for a single element that is both | `None` for an empty input, as `Iterator::min` gives |
| Java | `MinMax.of(values)` — `int[]`, `long[]`, `double[]` and `Iterable<T extends Comparable<? super T>>` arms | a record with `min()` and `max()` |
| C# | `MinMax<T>(this IEnumerable<T> values)` where `T : IComparable<T>` | `(T Min, T Max)` |
| JavaScript | `minMax(values)` — any `Iterable` | `[min, max]` |
| TypeScript | `minMax<T>(values: Iterable<T>): [T, T]` | a tuple |
| Python | `minmax(values: Iterable[T]) -> tuple[T, T]` | a tuple |
| C++ | *(omitted — `std::ranges::minmax`)* | |
| Ruby | *(omitted — `Enumerable#minmax`)* | |

| Concern | Decision |
|---|---|
| ties | the **first** of the equal smallest and the **first** of the equal largest, as `max` and `min` in this module. C++'s `minmax` gives the *last* largest; nothing depends on the two agreeing, since C++ is omitted |
| empty input | an error, as `max` and `min` are here — C's precondition `n > 0`, Go's panic, Java's `NoSuchElementException`, C#'s `InvalidOperationException`, JavaScript's `RangeError`, Python's `ValueError` — except Rust, whose `None` is the host's own answer to an empty `min` |
| passes | one, so it takes a once-only source — a generator, an iterator — which two calls cannot |
| NaN | as the host's own `min` and `max` treat it, so that `minmax(v)` is the pair of them, and the hosts give three answers. **A NaN anywhere is both results** in Go, as `slices.Min` and `slices.Max` propagate it, and in JavaScript and TypeScript, as `Math.min` and `Math.max` and this module's `min` and `max` do. **A NaN has a place in the order** in Java and C#: Java orders by `Double.compare` in its `double[]` arm and by `compareTo` in its object arm, one order, the one `Arrays.sort` uses, so a NaN is the maximum from any position and `-0.0` is below `0.0`; C# orders by `CompareTo`, as LINQ's `Min` and `Max` do, so a NaN is the minimum from any position and `{1.0, NaN, 2.0}` is `(NaN, 2.0)`. **A NaN follows `<`, and the answer depends on where it stands**, in C, as `morfo_max` and `morfo_min` above, and in Python, as the builtins `min` and `max`: `[NaN, 1, 3]` is `(NaN, NaN)` and `[1, NaN, 3]` is `(1, 3)`. Rust has no case: `T: Ord` leaves `f64` out |
| cost | O(n) comparisons, O(1) space |

**The name is two words in the camel-case hosts.** C++ and Ruby spell `minmax` as one
word and the snake-case ports follow them; Go, Java, C#, JavaScript and TypeScript have
no precedent of their own and take `MinMax` / `minMax`, as `MaxBy` and `maxBy` already
do.

**Every port that qualifies writes two passes today**: `slices.Min` and `slices.Max`,
`Min()` and `Max()`, `min(xs), max(xs)`. That is correct on an array, wrong on a
generator — the second pass finds it empty — and in JavaScript and TypeScript it is
`[Math.min(...xs), Math.max(...xs)]`, which throws `RangeError` past about 10⁵ elements,
the trap `max` and `min` are already admitted for. Java's
`summaryStatistics()` does it in one pass, for `int`, `long` and `double` streams only,
and computes a sum and a count nobody asked for.

## `pow`

An integer raised to an integer power, in the integer's own type: square and multiply,
with no trip through floating point.

| Language | Call |
|---|---|
| Go | `Pow[T Integer](base, exp T) T` |
| C, C++, C# | *(not decided — C and C++ ship only the floating-point `pow`, and C# reaches a fixed-size integer only through `BigInteger.Pow`)* |
| Rust | *(omitted — `i32::pow`)* |
| Java | *(omitted — `Math.powExact`, Java 25)* |
| JavaScript, TypeScript, Python, Ruby | *(omitted — `**`)* |

| Concern | Decision |
|---|---|
| result | the base's own type |
| `exp` | **precondition `exp >= 0`**; a negative power of an integer is not an integer. Go panics |
| `exp == 0` | `1`, `0` to the `0` included |
| overflow | wraps around, Go's defined behavior, as `Sum` does |
| cost | O(log exp) multiplications, O(1) space |

**Why Go qualifies.** `math.Pow` takes and returns `float64`, so an `int` is converted on
the way in and on the way out, and a `float64` holds an integer exactly only up to 2⁵³:
`int(math.Pow(3, 34))` is off by one. The other route is `big.Int.Exp`, three allocations
to raise one `int`.

## `mod_pow`

`base` raised to `exp`, modulo `mod`, without ever building the power: square and
multiply, taking the remainder after every product.

| Language | Call |
|---|---|
| C | `morfo_mod_pow(base, exp, mod)` — `int`, `long` and `long long` arms, the result in the type of `base` |
| C++ | `mod_pow(base, exp, mod)` — any `std::integral` |
| Go | `ModPow[T constraints.Integer](base, exp, mod T) T` — spelled with its own integer constraint, since morfo takes no dependency on `x/exp` |
| Rust | `mod_pow<T: ModPow>(base: T, exp: T, modulus: T) -> T` — implemented for the primitive integers |
| Java | `Modular.pow(base, exp, mod)` — `int` and `long` overloads |
| JavaScript | `modPow(base, exp, mod)` — all `number` or all `bigint` |
| TypeScript | `modPow(base: number, exp: number, mod: number): number`, and the same over `bigint` |
| C# | *(omitted — `BigInteger.ModPow`)* |
| Python | *(omitted — `pow(base, exp, mod)`)* |
| Ruby | *(omitted — `Integer#pow(exp, mod)`)* |

| Concern | Decision |
|---|---|
| result | always in `[0, mod)` — a negative `base` is reduced first, so `mod_pow(-2, 3, 5)` is `2`, Python's answer, not C's `-3` |
| `mod` | **precondition `mod >= 1`**; `mod == 1` gives `0` for every input |
| `exp` | **precondition `exp >= 0`**; a modular inverse (Python's negative exponent) is not this operation |
| `exp == 0` | `1 % mod`: `1`, or `0` when `mod` is `1` |
| overflow | none for any `mod` the type holds: every product is taken in twice the width — `unsigned _BitInt(128)` in C, `unsigned __int128` in C++, `u128` in Rust, `bits.Mul64` and `bits.Rem64` in Go, `Math.multiplyHigh` and a division of the two words by `mod` in Java, `BigInt` internally in JavaScript once `mod` passes 2²⁶·⁵, where a product of two residues stops being exact in a `number` |
| precondition failures | Go panics, Rust panics, Java and JS throw, C and C++ are undefined, as for `max` on an empty array |
| cost | O(log exp) multiplications, O(1) space |

**Every port that qualifies has either a loop or a big integer at the call site.**
C, C++, JavaScript and TypeScript write square-and-multiply by hand, and the C and
C++ loops are right only while `mod²` fits the type, which for 64 bits means `mod`
below 2³² — the contest moduli 10⁹+7 and 998244353 pass, a 64-bit hash modulus does
not. Go and Java reach for `big.Int.Exp` and `BigInteger.modPow`, three allocations to
raise one `int`, and Rust has no big integer in its standard library at all.

## `random_int`

A uniformly random integer in `[0, n)`.

| Language | Call |
|---|---|
| C | `morfo_random_int(n)` — `int`, `long` and `long long` arms |
| JavaScript | `randomInt(n)`, and `randomInt(lo, hi)` for `[lo, hi)`, the shape Node's own `crypto.randomInt` has |
| TypeScript | `randomInt(n: number): number`, `randomInt(lo: number, hi: number): number` |
| Go | *(omitted — `rand.IntN`)* |
| Rust | *(omitted — `rand::random_range`, a crate)* |
| C++ | *(omitted — `std::uniform_int_distribution`)* |
| Java | *(omitted — `RandomGenerator.nextInt(n)`)* |
| C# | *(omitted — `Random.Shared.Next(n)`)* |
| Python | *(omitted — `random.randrange`)* |
| Ruby | *(omitted — `rand(n)`)* |

| Concern | Decision |
|---|---|
| range | half-open, `[0, n)` and `[lo, hi)`, as every host's own spelling is |
| bias | none: C rejects the draws above the largest multiple of `n` below `RAND_MAX + 1` and draws again, combining two `rand()` calls where `n` exceeds `RAND_MAX` |
| `n` | `n >= 1`, `lo < hi`; otherwise C's precondition and JavaScript's `RangeError`. JavaScript also requires safe integers |
| randomness | the host's default generator; not for anything that must be unpredictable |
| cost | O(1) expected |

**C's `rand() % n` is biased** whenever `RAND_MAX + 1` is not a multiple of `n`, and
cannot reach past `RAND_MAX`, which is 32767 on some platforms. **JavaScript** has no
integer draw at all and writes `Math.floor(Math.random() * n)`.

## `bit_width`

The number of bits needed to write `n` — the position of its highest one bit plus one,
and 0 for 0.

| Language | Call |
|---|---|
| Java | `Bits.width(n)` — `int` and `long` overloads |
| C# | `n.BitWidth()` — `int`, `uint`, `long` and `ulong` |
| JavaScript | `bitWidth(n)` |
| TypeScript | `bitWidth(n: number): number` |
| C | *(omitted — `stdc_bit_width`)* |
| C++ | *(omitted — `std::bit_width`)* |
| Go | *(omitted — `bits.Len`)* |
| Rust | *(omitted — `bit_width`)* |
| Python | *(omitted — `int.bit_length`)* |
| Ruby | *(omitted — `Integer#bit_length`)* |

| Concern | Decision |
|---|---|
| zero | `0` |
| negative input | the two's-complement width of the type: 32 for a negative `int`, 64 for a negative `long`. Python's `bit_length` measures the magnitude instead, `(-5).bit_length()` being `3`; nothing depends on the two agreeing, since Python is omitted |
| JavaScript's domain | the low 32 bits, as `popcount` and every bitwise operator there take; a non-integer is an error |
| cost | O(1): one leading-zero count |

**Java, C# and JavaScript spell it as a subtraction**: `32 - Integer.numberOfLeadingZeros(n)`,
`32 - BitOperations.LeadingZeroCount(n)`, `32 - Math.clz32(n)` — correct, and a width
written into the call site, wrong the day the variable becomes a `long`.
