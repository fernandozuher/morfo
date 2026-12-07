# morfo — TypeScript

Ergonomic competitive-programming input reading, plus the collections, search,
combinatorics, string, math and nullish helpers TypeScript leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to npm yet. Until it is, install from a checkout:

```bash
npm install /path/to/morfo/typescript
```

Requires Node 26 or later. The package ships compiled `.js` plus `.d.ts`; `npm
publish` builds it first via `prepublishOnly`.

## 30 seconds

```ts
import { readLn, read, counter, sum, println } from 'morfo';

const n: number = read(Number); // one token
const arr: number[] = readLn(Number); // the rest of one line
const freq: Map<number, number> = counter(arr);

println([sum(arr), freq.size]); // one element per line
```

Reading is token-based: every function draws from one cursor over stdin, so calls
compose in the order you write them.

## API

Identical to the [JavaScript port](../javascript/README.md), with types.

### `io.input`

| Function                     | Description                                  |
| ---------------------------- | -------------------------------------------- |
| `read(parser)`               | one token, parsed                            |
| `read(p1, p2, …)`            | one token per parser, as a typed tuple (2–8) |
| `read(n, parser)`            | `n` tokens — may span lines                  |
| `read(n, parser, container)` | as above, passed through `container`         |
| `readLn(parser)`             | every token on one line                      |
| `readLn(parser, container)`  | as above, passed through `container`         |
| `skipInput(n = 1)`           | discard `n` tokens                           |
| `skipInputLn()`              | discard the rest of the line                 |

Reading past end of input, or a token that does not parse, throws.

A token is whatever the parser takes, and "does not parse" is a `NaN` result: the
parser is yours. Pass `Number`, never `parseInt` or `parseFloat` — those read the
number a token starts with and drop the rest, so `12abc` is 12 and nothing throws.
`Number` itself takes more than the decimal grammar the typed ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)): `0x10` is 16, `1e400` is
`Infinity`, and `5.0` passes where an integer is meant.

### `io.output`

`print(values, sep = ' ')`, `println(values)`

A number is written as the shortest text that reads back, with no exponent
(`0.1`, `1000000000000000000000`, where `String` writes `1e+21`), and
negative zero as `-0`.

### `collections`

`counter(values)`, `count(values, target)`, `countIf(values, predicate)`,
`reduceMany(values, op, seed, …)`, `sort(values)`, `isSorted(values)`,
`transform(values, f)`, `partition(values, predicate)`,
`takeWhile(values, predicate)`, `dropWhile(values, predicate)`,
`rotate(values, k)`, `chunk(values, n)`, `windows(values, n)`,
`uniqueBy(values, key)`, `shuffle(values)`, `sample(values, k)`,
`getOr(map, key, fallback)`, `nthElement(values, k)`, `merge(a, b)`,
`smallest(values, k)`, `largest(values, k)`, `chunkBy(values, same)`,
`zipLongest(a, b, fill?)`, `choice(values)`

The shapes vary: `isSorted`, `partition`, `takeWhile` and `dropWhile` take an
`Iterable<T>` and consume it once, so a generator works; `transform`, `rotate`,
`uniqueBy` and `shuffle` take a `T[]`, modify it and hand back the same array,
and `nthElement` takes a `T[]`, rearranges it and hands back the element it put
at `k`;
`chunk`, `windows` and `sample` take a `readonly T[]` and leave it alone; `getOr`
takes a `ReadonlyMap<K, V>`. `takeWhile` and `dropWhile` return a `Generator<T>`,
`chunk`, `windows` and `chunkBy` a `Generator<T[]>`.

`isSorted` has a second overload taking a comparator `(a: T, b: T) => number`,
shaped as `Array.prototype.sort`'s. `merge`, `smallest`, `largest`, `chunkBy` and
`zipLongest` take any `Iterable<T>` and hand back new arrays, leaving the input
alone; `choice` takes a `readonly T[]` and returns a `T`, throwing on empty input.
`zipLongest` has two overloads: with a `fill: T` it returns `[T, T][]`, and without
one the shorter side is filled with `undefined` and the pairs are
`[T | undefined, T | undefined][]`.

### `search`

`lowerBound(values, x)`, `upperBound(values, x)`, `search(values, sub)` — each a
`number`, an index into `values` and `-1` where `search` finds nothing — and
`binarySearch(values, x)`, a `boolean`. The two bounds and `binarySearch` want a
`readonly T[]` already sorted ascending.

### `combinatorics`

`combinations(values, r)`, `permutations(values, r = values.length)` — each a
`Generator<T[]>`, yielding a fresh array; `nextPermutation(values)`,
`prevPermutation(values)` — each a `boolean`, stepping a `T[]` in place and
answering `false` when there was no next (or previous) arrangement, having
wrapped the array around to the other end.

### `strings`

`countSubstring(s, sub)`, `reverse(s)`, `withCharAt(s, i, c)`, `splitN(s, sep, n)`

### `math`

`sum(values)`, `max(values)`, `min(values)`, `maxBy(values, key)`,
`minBy(values, key)`, `minMax(values)`, `gcd(values)`, `lcm(values)`,
`idiv(a, b)`, `popcount(n)`, `trailingZeros(n)`, `modPow(base, exp, mod)`,
`bitWidth(n)`, `randomInt(n)`, `randomInt(lo, hi)`

`maxBy` and `minBy` take an `Iterable<T>` and a key function
`(value: T) => K` — not a comparator — and throw on empty input, as `max` and
`min` do. `minMax` takes an `Iterable<T>` and returns a `[T, T]` tuple of the
smallest and the largest, in one pass; a `NaN` anywhere is both, as it is for
`min` and `max`. `modPow` has two overloads, all `number`
or all `bigint`, and answers in the type it was given; a mix does not compile.
`randomInt` has two overloads, `(n: number)` for `[0, n)` and
`(lo: number, hi: number)` for `[lo, hi)`.
`gcd` and `lcm` take integers only: a `NaN`, an infinity or a fraction throws
`RangeError` when the fold reaches it, where Euclid's loop would not end.

### `nullish`

`orIfNullish(...values)`, `orIfFalsy(...values)`

## Notes

What TypeScript adds:

- **`read(p1, p2, …)` returns a typed tuple** for any number of parsers, each
  position the result of its parser, so `const [name, age] = read(String, Number)`
  destructures with the right types.
- **The functions that compare take what `<` orders**: `Ordered`, a number, a bigint,
  a string, or an object whose `valueOf()` answers one (a `Date`). A plain object is
  refused by the compiler, where `minMax([{ a: 1 }, { a: 0 }])` would answer its
  first element twice; `maxBy`, `minBy` and `isSorted` with a comparator order
  anything.
- **`sort` is `number[]`-only** and takes no comparator. Anything else falls back to
  the host's `.sort()`.
- **`uniqueBy` compares keys by SameValueZero**, the rule `count`, `counter` and
  `Map` already follow here, so a `NaN` key folds and `0` and `-0` are one key.

And what a caller of either port has to know:

- **Eight functions change the array they are given.** `sort`, `transform`,
  `rotate`, `uniqueBy` and `shuffle` hand back the same reference, so the call
  chains; `nextPermutation` and `prevPermutation` answer a boolean, and
  `nthElement` the element it placed. `sample`, `smallest`, `largest` and `merge`
  never touch their input.
- **Seven functions are generators**: `takeWhile`, `dropWhile`, `chunk`, `windows`,
  `chunkBy`, `combinations` and `permutations`. Nothing is computed until it is
  asked for; spread or `Array.from` them to collect. Each array they yield is a
  fresh one.
- **`max`, `min` and `minMax` do not spread.** `Math.max(...arr)` throws
  `RangeError` past roughly 10⁵ elements; these loop, and take any iterable.
- **Integers are safe integers.** Above `Number.MAX_SAFE_INTEGER` `gcd` and `sum`
  lose exactness as any arithmetic does; an `lcm` that would pass it throws
  `RangeError`, and so does a `NaN`, an infinity or a fraction given to `gcd` or
  `lcm`. `modPow` takes three numbers or three bigints and multiplies in BigInt
  where a product of two residues would not be exact.
- **`idiv` truncates toward zero**, so `idiv(-7, 2)` is `-3`, not Python's `-4`.
- **`uniqueBy` is adjacent, not distinct**: it collapses runs, so it deduplicates
  fully only on input sorted by that key.
- **`counter` returns a `Map`**, not a plain object, which would turn every key
  into a string.
- **`shuffle`, `sample`, `choice` and `randomInt` draw from `Math.random()`**: not
  for anywhere unpredictability matters.
- **`reverse` and `withCharAt` count code points**, not UTF-16 units, so an emoji
  survives both.
- **The readers take stdin a chunk at a time**, never all of it up front, so an
  interactive run is not held until end of input.

The [JavaScript README](../javascript/README.md#notes) has the rest, function by
function; the two ports behave alike.

## Development

```bash
npm run build     # tsc
npm test          # tsc --noEmit, then node --test
npm run test:unit # the tests alone, no type check
npm run format
npm run example:basic
```
