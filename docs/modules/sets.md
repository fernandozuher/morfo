# Module: `sets`

The four relations between two sets that the host's own set type may not spell.
Reads no input — compose it with [`io.input`](io-input.md). Four functions:

| | |
|---|---|
| `is_subset` | every element of the first is in the second |
| `is_superset` | the same, the other way round |
| `is_disjoint` | they share no element |
| `symmetric_difference` | the elements in exactly one of them |

Six of the ten hosts ship all four as methods on their set type, so this module is
small on purpose: it exists for Go, which has no set type at all, and for the two
places where C++ and Java leave a relation to a hand-written loop.

**The inclusion rule**, as in [math.md](math.md).

## What a set is, per port

| Language | The set this module takes |
|---|---|
| Go | `map[T]struct{}` — the idiomatic set, and what `maps.Keys` composes with |
| C++ | anything that answers `contains` — `set`, `multiset`, `unordered_set`, `flat_set`, either map, or a hand-written set; the relations are on the elements, not the ordering |
| Java | `Set<T>` |

Go's choice matters and is not free: much Go code writes `map[T]bool` instead. The
empty struct is what the standard library's own set-shaped values use (`struct{}{}`
carries no bit of information to get wrong), and a `map[T]bool` set has a second
meaningless state — a key present with `false`. Callers holding `map[T]bool` should
convert once, not have these functions guess.

## `is_subset`, `is_superset`, `is_disjoint`

Predicates over two sets, allocating nothing and stopping at the first
counterexample.

| Language | `is_subset` | `is_superset` | `is_disjoint` |
|---|---|---|---|
| Go | `IsSubset[T comparable](s, other map[T]struct{}) bool` | `IsSuperset` | `IsDisjoint` |
| C++ | `is_subset(s, other)` | `is_superset(s, other)` | `is_disjoint(s, other)` |
| C# | *(omitted — `IsSubsetOf`, `IsSupersetOf`, `!Overlaps`)* | — | — |
| Java | *(omitted — `other.containsAll(s)`)* | *(omitted — `s.containsAll(other)`)* | *(omitted — `Collections.disjoint`)* |
| Rust | *(omitted — `is_subset`, `is_superset`, `is_disjoint`)* | — | — |
| JavaScript | *(omitted — `Set.prototype.isSubsetOf` and friends, ES2025)* | — | — |
| TypeScript | *(omitted — same)* | — | — |
| Python | *(omitted — `issubset`, `issuperset`, `isdisjoint`)* | — | — |
| Ruby | *(omitted — `subset?`, `superset?`, `disjoint?`)* | — | — |
| C | *(deferred — no stdlib set)* | *(deferred)* | *(deferred)* |

| Concern | Decision |
|---|---|
| empty first set | `is_subset` and `is_disjoint` are true of anything; `is_superset` is true only of another empty set |
| equal sets | subset and superset both true; disjoint only when both are empty |
| direction | `is_subset(s, other)` asks whether **s** is contained in **other**; `is_superset` is the mirror, not a synonym |
| cost | O(min(&#124;s&#124;, &#124;other&#124;)) lookups, O(1) space, early exit |
| the size shortcut | what buys that bound: a set larger than the one it is tested against cannot be a subset of it. It assumes distinct elements, so a `std::multiset` holding duplicates is judged by size rather than by cardinality — the one input shape where these answer a question the caller may not have asked |
| ordering | irrelevant; membership only |

**Why C++ qualifies, having `std::ranges::includes`.** `includes` requires *sorted*
ranges, so it is only usable on `std::set` and never on `unordered_set`, which is
the set most code reaches for. Its argument order is also the reverse of the reading
— `includes(other, s)` is "s is a subset of other" — which is a mistake that
compiles. `is_disjoint` has no stdlib spelling at all; the fold in the corpus is
`none_of` with a capturing lambda.

**Why Java does not.** `other.containsAll(s)` is a route, and one relation per
method call. The argument order reads backwards, which is a real cost, but the
inclusion rule asks for no route or a trap, and `containsAll` is neither.

**Why Go qualifies four times over.** Go has no set, no `containsAll`, and no
membership helper; every one of these is a four-line loop over a map today, and
`golang/go #77052` — a `sets` package — is open, not agreed.

## `symmetric_difference`

A new set holding the elements in exactly one of the two. Neither input is
modified.

| Language | Call |
|---|---|
| Go | `SymmetricDifference[T comparable](s, other map[T]struct{}) map[T]struct{}` |
| Java | `Sets.symmetricDifference(s, other)` → `Set<T>` |
| C++ | *(omitted — `std::ranges::set_symmetric_difference`)* |
| C# | *(omitted — `SymmetricExceptWith`, on a copy)* |
| Rust | *(omitted — `symmetric_difference`)* |
| JavaScript | *(omitted — `Set.prototype.symmetricDifference`, ES2025)* |
| TypeScript | *(omitted — same)* |
| Python | *(omitted — `symmetric_difference`, `^`)* |
| Ruby | *(omitted — `^`)* |
| C | *(deferred — no stdlib set)* |

| Concern | Decision |
|---|---|
| inputs | **never modified** — this is the distinction from C#'s `SymmetricExceptWith`, which mutates the receiver |
| empty inputs | the other set, copied |
| result type | a set of the same shape as the inputs; Java returns a `HashSet`, so iteration order is not the inputs' |
| cost | O(&#124;s&#124; + &#124;other&#124;) lookups and one allocation |

**Java qualifies here and nowhere else in this module**, because the JDK has no
symmetric difference in any form: the idiom is a mutable copy plus a
`remove`-or-`add` loop, which is four lines and reads as a puzzle. `Sets` is a new
holder class rather than a method on the existing `Elements`, since these take two
collections and return a relation, not an element.
