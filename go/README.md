# morfo — Go

Ergonomic competitive-programming input reading, plus the collections, math,
combinatorics, search, sets, strings and nullish helpers the Go stdlib leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Nothing is tagged yet, so point `go.mod` at a checkout:

```
require github.com/fernandozuher/morfo/go v0.0.0
replace github.com/fernandozuher/morfo/go => /path/to/morfo/go
```

Once a release exists (the module sits in a subdirectory, so its tags are
`go/v0.1.0` and the like):

```bash
go get github.com/fernandozuher/morfo/go
```

Requires Go 1.23 or later.

## 30 seconds

```go
import (
    "github.com/fernandozuher/morfo/go/morfoio"
    "github.com/fernandozuher/morfo/go/morfocollections"
    "github.com/fernandozuher/morfo/go/morfomath"
)

n := morfoio.Read[int]()                  // one token
arr := morfoio.ReadN[int](n)              // n tokens, may span lines
line := morfoio.ReadLn[int]()             // every token on one line

freq := morfocollections.Counter(line)    // map[int]int
morfoio.Println(morfomath.Sum(arr))
```

Reading is token-based: every function draws from one cursor over stdin, so calls
compose in the order you write them.

## API

### `morfoio`

| Function | Description |
|---|---|
| `Read[T]() T` | one token |
| `Read2[A, B]() (A, B)`, `Read3` … `Read8` | one token per type parameter |
| `ReadN[T](n int) []T` | `n` tokens — may span lines |
| `ReadNSet[T](n int) map[T]struct{}` | as above, deduplicated |
| `ReadLn[T]() []T` | every token on one line |
| `ReadLnSet[T]() map[T]struct{}` | as above, deduplicated |
| `SkipInput()`, `SkipInputN(n int)`, `SkipInputLn()` | discard |
| `Print[T](vs []T)` | one line, space-separated |
| `PrintSep[T](vs []T, sep string)` | one line, custom separator |
| `Println[T](vs []T)` | one element per line |
| `PrintlnSeq[T](vs iter.Seq[T])` | as above, over a lazy sequence |

A `float64` or a `float32` is written as the shortest text that reads back, with no
exponent (`0.1`, `1000000`, where `fmt` writes `1e+06`).

Reading past end of input, or a token that does not parse, panics.

A numeric token follows the one grammar the ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)), read by `strconv` in base ten:
`010` is ten, and `0x10`, `0b11` and `1_000`, which `fmt.Sscan` takes, are refused.
A floating-point token is decimal, or `inf`, `infinity` or `nan` in any case; a
number out of range panics, `1e400` as a `float64` included. A named type follows
its kind, and one that implements `fmt.Scanner` scans itself.

### `morfocollections`

| Function | Description |
|---|---|
| `Counter[T comparable](vs []T) map[T]int` | frequency map |
| `Count[T comparable](vs []T, target T) int` | occurrences of one value |
| `CountFunc[T any](vs []T, pred func(T) bool) int` | values satisfying a predicate |
| `At[S ~[]E, E any](vs S, i int) E` | negative index counts from the end |
| `ReduceMany2`, `ReduceMany3` … `ReduceMany8` | N folds over one `iter.Seq`, single pass |
| `Distinct[S ~[]E, E comparable](s S) S` | every duplicate removed, first occurrence kept; a new slice |
| `GroupBy[S ~[]E, E any, K comparable](s S, key func(E) K) map[K][]E` | elements gathered by key, each group in input order |
| `NthElement[S ~[]E, E cmp.Ordered](s S, k int) E` | in place, `s[k]` is what a sort would put there; panics unless `0 <= k < len(s)` |
| `Merge[S ~[]E, E cmp.Ordered](a, b S) S` | two ascending slices merged in O(n + m), ties from `a` first; a new slice |
| `Smallest[S ~[]E, E cmp.Ordered](s S, k int) S` | the `k` smallest, ascending; `k >= len(s)` gives all, `k < 0` panics; a new slice |
| `Largest[S ~[]E, E cmp.Ordered](s S, k int) S` | the `k` largest, descending, under the same rules |
| `ChunkBy[S ~[]E, E any](s S, same func(a, b E) bool) iter.Seq[S]` | runs of neighbours `same` holds for, as clipped subslices |
| `ZipLongest[S ~[]E, E any](a, b S, fill E) [][2]E` | pairs to the longer length, the shorter side filled |
| `GetOr[M ~map[K]V, K comparable, V any](m M, key K, fallback V) V` | the value stored for `key`, or `fallback` when there is none; `m` is not modified |
| `Partition[S ~[]E, E any](vs S, pred func(E) bool) (S, S)` | the elements satisfying `pred` and the rest, each in input order, in one pass |
| `TakeWhile[S ~[]E, E any](vs S, pred func(E) bool) S` | the leading elements `pred` holds for, as a clipped subslice |
| `DropWhile[S ~[]E, E any](vs S, pred func(E) bool) S` | what `TakeWhile` leaves, as a clipped subslice |
| `Transform[S ~[]E, E any](vs S, f func(E) E) S` | `f` applied to every element in place; returns `vs` |
| `Windows[S ~[]E, E any](vs S, n int) iter.Seq[S]` | every run of `n` consecutive elements, sliding by one, as subslices; `n < 1` panics |

### `morfostrings`

| Function | Description |
|---|---|
| `WithCharAt(s string, i int, c rune) string` | `s` with the rune at index `i` replaced; a new string |
| `Reverse(s string) string` | runes in the opposite order; an invalid byte is moved as a unit of its own |

### `morfomath`

| Function | Description |
|---|---|
| `Sum[T Number](vs []T) T` | over a slice |
| `SumSeq[T Number](seq iter.Seq[T]) T` | over a lazy sequence |
| `MaxSeq`, `MinSeq[T cmp.Ordered](seq iter.Seq[T]) T` | over a lazy sequence; panic on empty |
| `Gcd`, `Lcm[T Integer](vs []T) T` | folds over integers |
| `Abs[T Signed](v T) T` | absolute value |
| `MinMax[S ~[]E, E cmp.Ordered](s S) (E, E)` | smallest and largest in one pass; panics on empty |
| `Pow[T Integer](base, exp T) T` | integer power in the integer's own type, no trip through `float64`; wraps on overflow, panics on `exp < 0` |
| `ModPow[T Integer](base, exp, mod T) T` | `base^exp % mod` in `[0, mod)`, 128-bit products; panics on `mod < 1` or `exp < 0` |
| `Sign[T Number](n T) int` | -1, 0 or 1; a `NaN` and both zeroes give 0 |
| `SaturatingAdd`, `SaturatingSub[T Integer](a, b T) T` | the sum or difference clamped at `T`'s bounds instead of wrapping |

### `morfocombinatorics`

| Function | Description |
|---|---|
| `Combinations[T any](vs []T, r int) iter.Seq[[]T]` | every unordered selection of `r` elements, by position, in lexicographic order; each a new slice; `r < 0` panics |
| `Permutations[T any](vs []T, r int) iter.Seq[[]T]` | every ordered selection of `r` elements, under the same rules |
| `NextPermutation[T cmp.Ordered](vs []T) bool` | in place, the next arrangement in lexicographic order; `false`, and `vs` back to ascending, when there is none |
| `PrevPermutation[T cmp.Ordered](vs []T) bool` | the same towards the previous arrangement |

### `morfosearch`

| Function | Description |
|---|---|
| `Search[T comparable](vs, sub []T) int` | where `sub` first starts inside `vs`, or -1; an empty `sub` is found at 0 |
| `Mismatch[T comparable](a, b []T) int` | the first index at which `a` and `b` differ, the length of their common prefix |

### `morfosets`

A set is a `map[T]struct{}`.

| Function | Description |
|---|---|
| `IsSubset[T comparable](s, other map[T]struct{}) bool` | whether every element of `s` is in `other` |
| `IsSuperset[T comparable](s, other map[T]struct{}) bool` | whether every element of `other` is in `s` |
| `IsDisjoint[T comparable](s, other map[T]struct{}) bool` | whether the two share no element |
| `SymmetricDifference[T comparable](s, other map[T]struct{}) map[T]struct{}` | the elements in exactly one of the two; a new set |

### `morfonullish`

| Function | Description |
|---|---|
| `OrIfNil[T any](vs ...*T) *T` | first non-nil pointer |
| `OrIfFalsy[T comparable](vs ...T) T` | first non-zero value |

## Notes

- **`OrIfNil` takes pointers.** A pointer is the only absence a Go generic can test
  for; over `comparable`, zero and absent are the same bit pattern, so a bare
  `OrIfNil(0, 10)` could not tell them apart. `OrIfFalsy` is the one that treats zero as
  falsy.
- **`Abs` exists because `math.Abs` is `float64`-only** and the generic proposals
  died, so integer call sites otherwise hand-write it or round-trip through
  `float64`.
- **The `Seq` folds have no slice equivalent** — `slices.Max` and `slices.Min`
  already cover slices. `MaxSeq(maps.Values(m))` is the shape with no stdlib route,
  since Go has no fold over `iter.Seq` at all.
- **No `Sort` or `Unique`** — `slices.Sort` and `slices.Compact` already are those.
  `Distinct` is not `Compact`: it drops every repeat, not only a neighbour's.
- **`ModPow` takes no dependency on `x/exp`.** Its `Integer` is morfomath's own, the
  one `Gcd` and `Lcm` use, and every product goes through `bits.Mul64` and
  `bits.Rem64`, so a modulus near 2⁶³ is as safe as 10⁹+7.
- **`Merge`, `Smallest` and `Largest` order by `cmp.Less`**, `slices.Sort`'s own, so a
  `NaN` counts as the smallest. `Smallest` and `Largest` copy, run `NthElement` on the
  copy and sort the first `k`, O(n + k log k) where `slices.Sorted` and a prefix cost
  O(n log n).
- **`ChunkBy` takes two neighbours**, as Rust's and C++'s `chunk_by` do; a key is
  `func(a, b E) bool { return key(a) == key(b) }`. Its runs alias the input, as
  `slices.Chunk`'s do.
- **`Reverse` is by rune, not by byte**: reversing `[]byte(s)` splits every multi-byte
  rune. Unlike a round trip through `[]rune`, it leaves an invalid byte as it was rather
  than turning it into U+FFFD.
- **`Count` uses `==`**, so `Count([]float64{math.NaN()}, math.NaN())` is 0. The
  JavaScript port implements SameValueZero and answers 1; each follows its host.

## Development

What CI runs, from this folder:

```bash
go build ./...
go vet ./...
go test ./...
go build -o .iodriver ./internal/iodriver && python3 ../tests/run_io.py go   # the shared I/O fixtures
gofmt -l .                                                                    # prints nothing when formatted
go run ./examples < input.txt
```

The measurements that need real time are not part of `go test ./...`; run them alone
on a quiet machine:

```bash
go test -tags morfo_local -v ./internal/local
```
