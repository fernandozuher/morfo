# morfo — Java

Ergonomic competitive-programming input reading, plus the collections, math,
combinatorics, search, sets, strings and nullish helpers the JDK leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to Maven Central yet. Until it is, publish to your local repository:

```bash
./gradlew :lib:publishToMavenLocal
```

```kotlin
dependencies {
    implementation("io.github.fernandozuher:morfo:0.1.0")
}
```

Requires JDK 25.

## 30 seconds

```java
import morfo.io.Reader;
import morfo.io.Writer;
import morfo.collections.Counter;
import morfo.math.Sum;

int n = Reader.read(Integer::parseInt);        // one token
int[] arr = Reader.readLnInts();               // every token on one line
var freq = Counter.of(List.of(1, 2, 2, 3));    // Map<Integer, Integer>

Writer.println(List.of(Sum.ofInts(arr), freq.size()));
```

Reading is token-based: every method draws from one cursor over `System.in`, so
calls compose in the order you write them.

## API

### `morfo.io.Reader`

| Method | Description |
|---|---|
| `read(parser)` | one token, parsed |
| `read(n, parser)` | `n` tokens as a `List` — may span lines |
| `read(n, parser, factory)` | as above, into a supplied collection |
| `readLn(parser, factory)` | one line, split, into a supplied collection |
| `readLnBooleans()`, `readLnBytes()`, `readLnShorts()`, `readLnChars()`, `readLnInts()`, `readLnLongs()`, `readLnFloats()`, `readLnDoubles()` | one line, split, as a primitive array |
| `readLnStrings()` | one line, split, as a `String[]` |
| `skipInput()`, `skipInput(n)`, `skipInputLn()` | discard |

Reading past end of input throws `UncheckedIOException` wrapping `EOFException` —
unchecked, because the tokenizer is reached from call sites that declare no checked
exception. A token that does not parse throws whatever the parser throws.

A read is assigned before it is printed: `System.out.println(Reader.read(Integer::parseInt))`
does not compile ("reference to println is ambiguous"), because the inference cannot
choose between `println(char[])` and `println(String)` for a `T` it has yet to fix.
`int n = Reader.read(Integer::parseInt);` fixes it, and so does
`Reader.<Integer>read(Integer::parseInt)`.

`readLnBytes`, `readLnShorts`, `readLnInts`, `readLnLongs`, `readLnFloats` and
`readLnDoubles` name their type, and follow the one grammar the ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)): ASCII decimal digits with an
optional sign for an integer; digits with an optional point and exponent, or `inf`,
`infinity` or `nan` in any case, for a `float` or a `double`. That is narrower than
`java.lang`: `٣`, `1d`, `1.5f` and `0x1p3` throw `NumberFormatException`, and so
does `1e400`, which `Double.parseDouble` reads as infinity. With `read(parser)` and
`readLn(parser, factory)` a token is whatever the parser takes.

The eight primitive `readLn*` methods exist because generics erase to `Object` and
cannot produce a primitive array. `readLn(parser, factory)` covers every reference
type.

### `morfo.io.Writer`

`print(collection, sep)` and `println(iterable)`, plus `int[]`, `long[]`,
`float[]` and `double[]` overloads of each. A `double` or a `float`, boxed or not, is
written as the shortest text that reads back, with no exponent and no trailing `.0`
(`0.1`, `2`, `10000000`, where `Double.toString` writes `2.0` and `1.0E7`).

### `morfo.collections`

| Method | Description |
|---|---|
| `Counter.of(Iterable<T>)` | frequency map |
| `Elements.at(values, index)` | negative index counts from the end; ten overloads |
| `ReduceMany.of(stream, op, seed, …)` | N folds in one pass, returning `Reduced2`…`Reduced8` |
| `Sequences.nthElement(values, k)` | settles position `k` in place, as a sort would, and returns it; `List<T>`, `int[]`, `long[]` and `double[]` overloads |
| `Sequences.isSorted(values, cmp)` | whether it is in the order a sort with the `Comparator` `cmp` would give; `Iterable<T>` and `T[]` overloads |
| `Sequences.merge(a, b)` | two ascending sequences merged into a new one in O(n + m); ties take `a`'s first; `List<T>`, `int[]`, `long[]` and `double[]` overloads |
| `Sequences.smallest(values, k)` | the `k` smallest, ascending, in O(n + k log k); same four overloads |
| `Sequences.largest(values, k)` | the `k` largest, descending; same four overloads |
| `Sequences.chunkBy(values, same)` | the runs of neighbours `same.test(previous, current)` keeps together, as `List<List<T>>` |
| `Sequences.zipLongest(a, b, fill)` | pairs until the longer ends, the shorter filled with `fill`, as `List<Sequences.Pair<T>>` |
| `Sequences.uniqueBy(values, key)` | each run of adjacent elements sharing a key collapsed to its first; a new list |
| `Sequences.sample(values, k)` | `k` elements drawn at random without replacement, in O(k); the input keeps its order; `k` negative or past the size throws `IllegalArgumentException` |

### `morfo.math`

| Method | Description |
|---|---|
| `Sum.ofInts/ofLongs/ofFloats/ofDoubles(values)` | array and boxed-`Iterable` overload each |
| `Gcd.ofInts/ofLongs(values)` | array and boxed overload each |
| `Lcm.ofInts/ofLongs(values)` | array and boxed overload each |
| `MinMax.of(values)` | smallest and largest in one pass, as a record with `min()` and `max()`; `int[]`, `long[]`, `double[]` and `Iterable<T>` overloads |
| `Modular.pow(base, exp, mod)` | `base` to the `exp` modulo `mod`, in `[0, mod)`; `int` and `long` overloads |
| `Bits.width(n)` | the bits needed to write `n`, 0 for 0, the type's width for a negative; `int` and `long` overloads |
| `Saturating.add(a, b)`, `Saturating.sub(a, b)` | the sum or difference clamped at the type's bounds instead of wrapping; `int` and `long` overloads |

### `morfo.combinatorics`

| Method | Description |
|---|---|
| `Combinatorics.combinations(values, r)` | a lazy `Stream<List<T>>` of every unordered selection of `r` elements, by position; a new list per item; a negative `r` throws `IllegalArgumentException` |
| `Combinatorics.permutations(values, r)`, `permutations(values)` | every ordered selection of `r` elements, or every full ordering, under the same rules |
| `Combinatorics.nextPermutation(values)` | in place, the next arrangement in lexicographic order; `false`, and the list back to ascending, when there is none |
| `Combinatorics.prevPermutation(values)` | the same towards the previous arrangement |

### `morfo.search`

| Method | Description |
|---|---|
| `Search.lowerBound(values, x)` | the first index whose element is not less than `x`, in a sequence sorted ascending; `List<T>`, `T[]`, `int[]`, `long[]` and `double[]` overloads |
| `Search.upperBound(values, x)` | the first index whose element is greater than `x`; same five overloads |

### `morfo.sets`

| Method | Description |
|---|---|
| `Sets.symmetricDifference(s, other)` | the elements in exactly one of the two sets, as a new `HashSet`; neither input is modified |

### `morfo.strings`

| Method | Description |
|---|---|
| `Strings.countSubstring(s, sub)` | how many non-overlapping occurrences of `sub` are in `s`, counted from the left |
| `Strings.withCharAt(s, index, c)` | `s` with the `char` at `index` replaced, as a new string; an index outside it throws `StringIndexOutOfBoundsException` |

### `morfo.nullish`

| Method | Description |
|---|---|
| `OrIfNull.orIfNull(T... values)` | first non-null |
| `OrIfFalsy.orIfFalsy(T... values)` | first truthy |

## Notes

- **`readLn` is spelled with a capital L**, unlike the C++ and C ports.
  `BufferedReader.readLine` settled that word boundary in Java, and matching the host
  beats matching the other ports.
- **The parser is passed explicitly** as a `Function<String, T>` (`Integer::parseInt`),
  because Java has no common "parseable" interface to dispatch on. Same shape as the
  JavaScript and TypeScript ports' `parser` argument.
- **`readLn(parser, factory)` requires both arguments.** There is no implicit
  "just pass the element type, get an array back" form: the returned container is
  always spelled out at the call site.
- **`readLnBooleans` rejects a token it cannot parse.** It accepts only `"true"` and
  `"false"`, case-insensitively, rather than using `Boolean.parseBoolean`, which
  never throws and turned `"yes"`, `"1"` and a typo'd `"ture"` all into `false`.
- **`OrIfFalsy`'s falsy set is morfo's**, so an empty `Map` and an empty `int[]` are falsy,
  and `BigDecimal("0.00")` is falsy through `signum`, not `doubleValue`.
- **`ReduceMany` returns a record** because Java has no tuple. `Reduced2`…`Reduced8`
  give named, typed accessors at no runtime cost.
- **`MinMax.of` returns a record for the same reason**: `IntPair`, `LongPair`,
  `DoublePair` or `Pair<T>`, each with `min()` and `max()`, so
  `var range = MinMax.of(arr);` reads alike over all four.
- **`Modular.pow` never overflows**, whatever the `long` modulus: a product of two
  residues is read whole through `Math.multiplyHigh` and, when it needs more than 63
  bits, divided by the modulus as a 128-bit number. It allocates nothing, where
  `BigInteger.modPow` allocates three big integers; with a 62-bit modulus the two take
  the same time. A negative `base` gives the residue, `Modular.pow(-2, 3, 5) == 2`.
- **`MinMax.of` over a `double[]` orders by `Double.compare`**, as `Arrays.sort` and
  the `Iterable<Double>` arm's `compareTo` do: a `NaN` is the maximum wherever it
  stands, and `-0.0` is below `0.0`.
- **`Sequences.nthElement` rearranges its input** — that is the operation — and leaves
  both sides of `k` in no particular order. The `double[]` arm orders by
  `Double.compare`, as `Arrays.sort` does.
- **`Sequences.smallest` and `largest` never touch their input**: they run `nthElement`
  on a copy and sort only the `k` kept. `k` past the length gives everything, sorted,
  as Python's `heapq.nsmallest` does; a negative `k` throws `IllegalArgumentException`.
  The `double[]` arms, and `merge`'s, order by `Double.compare`, as `Arrays.sort` does.
- **`Sequences.zipLongest` returns `Sequences.Pair<T>`**, a record with `first()` and
  `second()`, for the reason `MinMax.of` returns one; one `T` serves both sides and the
  fill, and either half may be `null`.
- **The library does not compile with `--enable-preview`**, deliberately: a preview
  class file refuses to load on any JDK but the one that built it.
- **The tokenizer reads a block at a time** into a `char` buffer of its own, over one
  `InputStreamReader`, and cuts each token out of it: one `String` a token, and none
  for a token `skipInput` throws away. A block is whatever `System.in` has ready, so
  an interactive read waits for no more than the line it needs. `readLn` cuts a
  line's tokens out as it parses them, with no regex and no array of strings. Two
  million integers take `read(Long::parseLong)` 0.15 s and `readLnLongs()` 0.21 s,
  where `BufferedReader`, `StringTokenizer` and `Long.parseLong` take 0.16 s;
  `read(n, Long::parseLong)` takes 0.28 s, the rest of it boxing into the `List<Long>`.
- **`System.setIn` is not a usable test seam.** The tokenizer captures an
  `InputStreamReader` over `System.in` on class init, so a later swap is ignored and
  the reader keeps draining the first fixture. See
  [architecture.md](../docs/architecture.md#testing).

## Development

Use the wrapper the repo ships, not a system Gradle:

```bash
./gradlew :lib:build                  # compiles and runs the tests
python3 ../tests/run_io.py java       # the shared I/O fixtures, after the build
./gradlew :examples:run < input.txt   # the example, examples/src/main/java/Basic.java
```

`Basic.java` is a compact source file (`void main()`, no package): it is there to be
run and read, not imported, and `examples` exists only to run it.
