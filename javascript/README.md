# morfo — JavaScript

Ergonomic competitive-programming input reading, plus the collections, search,
combinatorics, string, math and nullish helpers JavaScript leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to npm yet. Until it is, install from a checkout:

```bash
npm install /path/to/morfo/javascript
```

Requires Node 26 or later.

This package is plain JavaScript and carries no type declarations. The
[TypeScript port](../typescript) is the same API with its types, shipped as
compiled `.js` plus `.d.ts`: a TypeScript project, or an editor that should know
what each function takes, installs that one.

## 30 seconds

```js
import { readLn, read, counter, sum, println } from 'morfo-js';

const n = read(Number); // one token
const arr = readLn(Number); // the rest of one line, as numbers
const freq = counter(arr); // Map<number, number>

println([sum(arr), freq.size]); // one element per line
```

Reading is token-based: every function draws from one cursor over stdin, so calls
compose in the order you write them.

## API

### `io.input`

| Function                     | Description                                |
| ---------------------------- | ------------------------------------------ |
| `read(parser)`               | one token, parsed                          |
| `read(p1, p2, …)`            | one token per parser, returned as an array |
| `read(n, parser)`            | `n` tokens, as an array — may span lines   |
| `read(n, parser, container)` | as above, passed through `container`       |
| `readLn(parser)`             | every token on one line                    |
| `readLn(parser, container)`  | as above, passed through `container`       |
| `skipInput(n = 1)`           | discard `n` tokens                         |
| `skipInputLn()`              | discard the rest of the line               |

Reading past end of input, or a token that does not parse, throws.

A token is whatever the parser takes, and "does not parse" is a `NaN` result: the
parser is yours. Pass `Number`, never `parseInt` or `parseFloat` — those read the
number a token starts with and drop the rest, so `12abc` is 12 and nothing throws.
`Number` itself takes more than the decimal grammar the typed ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)): `0x10` is 16, `1e400` is
`Infinity`, and `5.0` passes where an integer is meant.

### `io.output`

| Function                   | Description               |
| -------------------------- | ------------------------- |
| `print(values, sep = ' ')` | one line, joined by `sep` |
| `println(values)`          | one element per line      |

A number is written as the shortest text that reads back, with no exponent
(`0.1`, `1000000000000000000000`, where `String` writes `1e+21`), and
negative zero as `-0`.

### `collections`

| Function                          | Description                                            |
| --------------------------------- | ------------------------------------------------------ |
| `counter(values)`                 | frequency `Map`, O(n)                                  |
| `count(values, target)`           | occurrences of one value, O(1) space                   |
| `countIf(values, predicate)`      | values satisfying a predicate                          |
| `reduceMany(values, op, seed, …)` | N folds in one pass                                    |
| `sort(values)`                    | ascending, numeric, **in place**                       |
| `isSorted(values, cmp?)`          | whether it is already in order — ascending, or `cmp`'s |
| `transform(values, f)`            | `f` over every element, **in place**                   |
| `partition(values, predicate)`    | `[kept, rest]`, each in the input's own order          |
| `takeWhile(values, predicate)`    | the leading run satisfying it, lazily                  |
| `dropWhile(values, predicate)`    | everything after that run, lazily                      |
| `rotate(values, k)`               | the first `k` moved to the back, **in place**          |
| `chunk(values, n)`                | consecutive blocks of `n`, the last one short          |
| `windows(values, n)`              | every run of `n`, sliding by one                       |
| `uniqueBy(values, key)`           | adjacent runs sharing a key collapsed, **in place**    |
| `shuffle(values)`                 | a uniform random order, **in place**                   |
| `sample(values, k)`               | `k` elements without replacement; input untouched      |
| `getOr(map, key, fallback)`       | a map lookup with a fallback, in one probe             |
| `nthElement(values, k)`           | the k-th smallest, placed at `k`, **in place**         |
| `merge(a, b)`                     | two sorted sequences into one sorted array, O(n + m)   |
| `smallest(values, k)`             | the `k` smallest, ascending; input untouched           |
| `largest(values, k)`              | the `k` largest, descending; input untouched           |
| `chunkBy(values, same)`           | the runs of neighbours `same` keeps together, lazily   |
| `zipLongest(a, b, fill)`          | pairs until the longer ends, the shorter filled        |
| `choice(values)`                  | one element at random                                  |

### `search`

Every one but `binarySearch` hands back an index, never an element.

| Function                  | Description                                   |
| ------------------------- | --------------------------------------------- |
| `lowerBound(values, x)`   | first index not before `x`, in a sorted array |
| `upperBound(values, x)`   | first index after `x`, in a sorted array      |
| `binarySearch(values, x)` | whether `x` is present, in a sorted array     |
| `search(values, sub)`     | where `sub` starts inside `values`, or `-1`   |

### `combinatorics`

| Function                                  | Description                              |
| ----------------------------------------- | ---------------------------------------- |
| `combinations(values, r)`                 | every unordered selection of `r`, lazily |
| `permutations(values, r = values.length)` | every ordered selection of `r`, lazily   |
| `nextPermutation(values)`                 | the next arrangement, **in place**       |
| `prevPermutation(values)`                 | the previous arrangement, **in place**   |

Both in-place forms return `false` when there was no next (or previous)
arrangement, having wrapped the array around to the other end — the contract
`std::next_permutation` has, and what makes a do-while over every arrangement
terminate.

### `strings`

| Function                  | Description                                   |
| ------------------------- | --------------------------------------------- |
| `countSubstring(s, sub)`  | non-overlapping occurrences of `sub`          |
| `reverse(s)`              | the string backwards, by code point           |
| `withCharAt(s, index, c)` | the string with position `index` replaced     |
| `splitN(s, sep, n)`       | at most `n` pieces, the last holding the rest |

### `math`

| Function                            | Description                                    |
| ----------------------------------- | ---------------------------------------------- |
| `sum(values)`                       | O(n), no spread; fractions summed exactly      |
| `max(values)`, `min(values)`        | O(n) over any iterable; throws on empty        |
| `maxBy(values, key)`, `minBy(…)`    | the same, by a key; the first winner on a tie  |
| `minMax(values)`                    | `[min, max]` in one pass; throws on empty      |
| `gcd(values)`, `lcm(values)`        | folds over integers                            |
| `idiv(a, b)`                        | integer division, truncating toward zero       |
| `popcount(n)`                       | bits set in a 32-bit integer                   |
| `trailingZeros(n)`                  | zero bits below the lowest set bit             |
| `modPow(base, exp, mod)`            | `base ** exp % mod`, exact; numbers or bigints |
| `bitWidth(n)`                       | bits needed to write a 32-bit integer          |
| `randomInt(n)`, `randomInt(lo, hi)` | a uniform integer in `[0, n)` or `[lo, hi)`    |

### `nullish`

| Function                 | Description              |
| ------------------------ | ------------------------ |
| `orIfNullish(...values)` | first non-null/undefined |
| `orIfFalsy(...values)`   | first truthy             |

## Notes

- **The readers take stdin a chunk at a time**, with `readSync`, never all of it
  up front, so an interactive run is not held until end of input. A chunk is
  decoded once and tokens are slices of that string; a token is handed out when
  the whitespace that ends it has been read. `read(n, parser)` grows its array as
  tokens arrive: a count larger than the input ends at the end of input.
- **`sort` mutates.** It sorts the array you pass and returns the same reference.
  It exists because `[2, 10, 1].sort()` gives `[1, 10, 2]` — the default comparator
  is lexicographic, a silent wrong answer on numbers.
- **`max`/`min` do not spread.** `Math.max(...arr)` throws `RangeError` past roughly
  10⁵ elements, a size contest inputs reach; these loop instead, and take any
  iterable.
- **`counter` returns a `Map`**, not a plain object — an object keyed by arbitrary
  input coerces every key to a string and is a prototype-pollution hazard.
- **`idiv` truncates toward zero**, so `idiv(-7, 2)` is `-3`, not Python's `-4`.
- **Numbers above `Number.MAX_SAFE_INTEGER`** lose exactness silently in `gcd`
  and `sum`, as they do anywhere else in JavaScript. An `lcm` that would pass it
  throws `RangeError` instead of returning a rounded number.
- **`gcd` and `lcm` take integers only.** A `NaN`, an infinity or a fraction throws
  `RangeError`, and a value that is not a number (a numeric string, a bigint)
  `TypeError`, when the fold reaches it: on a `NaN` Euclid's loop would not end.
- **Seven more functions mutate.** `transform`, `rotate`, `uniqueBy` and `shuffle`
  change the array you pass and hand back the same reference, so the call chains;
  `nextPermutation` and `prevPermutation` change it and answer a boolean, and
  `nthElement` changes it and answers the element it placed.
  `sample` is the exception in that family — it never touches `values`, which is
  what the shuffle-then-slice fold gets wrong.
- **`uniqueBy` is adjacent, not distinct.** It collapses runs, so it deduplicates
  fully only on input already sorted by that key — `sort` first otherwise. The
  `new Map(...)` idiom is the other operation, and keeps the _last_ of each group.
- **Seven functions are generators**: `takeWhile`, `dropWhile`, `chunk`, `windows`,
  `chunkBy`, `combinations` and `permutations`. Nothing is computed until it is
  asked for, so a caller that stops early pays for nothing past the item it stopped
  on; spread or `Array.from` them to collect. The five yielding arrays yield a fresh
  one each time, never a reused buffer, so collecting them is safe.
- **`shuffle`, `sample`, `choice` and `randomInt` draw from `Math.random()`** — fine
  for sampling and for shuffling test input, and **not** suitable where
  unpredictability matters. `randomInt` rejects the draws above the largest multiple
  of the range, so it has no bias, and `choice` draws its index through it; both are
  half-open, and `randomInt` takes safe integers only, `lo < hi`, or throws
  `RangeError`, as `choice` does on an empty array.
- **`lowerBound` and `upperBound` assume a sorted array.** An unsorted one gives an
  unspecified index, never a crash. The half-open range between them is exactly the
  run of elements equal to `x`, so its length counts them. `binarySearch` is
  `lowerBound` and one `===` test, so it answers `false` on an empty array and
  for any `x` below or above every element.
- **`nthElement` mutates and compares with `<`**, never the default string sort:
  index `k` ends up holding what a full sort would put there, nothing greater
  before it and nothing smaller after it, the two sides in no particular order.
  It is introselect, O(n) on average and O(n log n) at worst. A `k` outside
  `0 <= k < values.length` is a `RangeError`.
- **`merge` is stable and linear**: both inputs sorted ascending, any iterable, and
  of two equal elements the one from `a` comes first. It never calls `Array#sort`.
- **`smallest` and `largest` copy, select and sort only the `k`**: `nthElement` on
  a copy, then a sort of the `k` it set apart, O(n + k log k). A `k` at or past the
  length gives every element sorted, as Python's `nsmallest` does; a negative one
  is a `RangeError`.
- **`chunkBy` takes a binary predicate** on two neighbours, as Rust's and C++'s
  `chunk_by` do; a key spells `(a, b) => key(a) === key(b)`.
- **`zipLongest` fills only past the end** of the shorter side, so a real `null` in
  the data stays; `fill` defaults to `undefined`.
- **`isSorted(values, cmp)` takes a comparator shaped as `sort`'s**: the order
  holds while `cmp(previous, value)` is not positive.
- **`minMax` is one pass**, so it reads a generator, which two calls cannot, and
  does not spread. Ties go to the first of the equal smallest and largest, and
  a `NaN` anywhere is both answers, as it is for `min` and `max`.
- **`modPow` takes three numbers or three bigints**, never a mix (`TypeError`),
  and answers in the same type, always in `[0, mod)` — `modPow(-2, 3, 5)` is `2`.
  Numbers must be safe integers. Past `mod = 94906265` (√2⁵³) a product of two
  residues stops being exact in a double, so from there it multiplies in BigInt
  internally: `modPow(3, 200, 1_000_000_007)` is right where the hand loop is not.
  `mod < 1` and a negative `exp` are `RangeError`s.
- **`popcount`, `trailingZeros` and `bitWidth` are 32-bit**, the width the bitwise
  operators already work in: an argument outside it, or one with a fraction, is a
  `RangeError` rather than the silent truncation `n | 0` would perform.
  `trailingZeros(0)` is 32, `bitWidth(0)` is 0, and a negative `n` is 32 bits wide.
- **`reverse` and `withCharAt` count code points**, not UTF-16 units, so an emoji
  survives both — which `s.split('')` and the `s.slice(0, i) + c + s.slice(i + 1)`
  sandwich do not.
- **`splitN` keeps the rest of the string.** `s.split(sep, n)` stops after `n`
  pieces and throws the rest away; `splitN('a,b,c,d', ',', 2)` is `['a', 'b,c,d']`.
  An empty `sep` or an `n` below 1 is a `RangeError`.

## Development

What CI runs, from this directory:

```bash
npm test                                 # node --test, src/**/*.test.js and tests/**/*.test.js
python3 ../tests/run_io.py javascript    # the shared I/O fixtures
npx prettier --check .                   # npm run format rewrites instead
npm run example:basic < input.txt
```
