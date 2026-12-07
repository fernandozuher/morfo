# Morfo — Architecture

## What this is

One library per language, giving the same abstractions the same shape wherever the
target language allows it, so knowledge of the API transfers between languages.

## Source of truth

The module docs under `modules/` are canonical — not any one port. Each fixes an
operation's name, semantics and edge cases (empty input, overflow, ownership), plus
a parity table of how every port spells it. A design is settled when that file says
so; the ports then implement it.

**No language leads.** A port is only eligible to implement what its own stdlib
lacks, so the richer a stdlib is, the less often its port qualifies at all —
designating one as the origin would either block the work or force it to duplicate
its own stdlib under the morfo name.

Deciding a design, in order:

1. **Name and shape follow the host's own stdlib precedent.** `readln` is `readLn`
   in Java because `BufferedReader.readLine` settled it there, `read_ln` in Rust
   because `BufRead::read_line` did. Matching the host beats matching the other
   ports.
2. **Cross-port consistency breaks ties** where no host precedent exists. JavaScript
   and TypeScript got `readLn` on those grounds alone.
3. **Semantics follow the host too, where languages genuinely disagree.** `sum`
   wraps in Go and widens in C because their overflow rules differ; one shared
   return type would have been parity in name only.

Never manufacture a precedent in a language that has none. Reaching for a
superficially similar stdlib function yields a false anchor and a wrong answer.

Rule 1 governs a function's name and shape, not which module it lives in. Module
membership is morfo's own taxonomy, fixed under `modules/`, and a port expresses it
however its language allows — or not at all, as JS/TS and Rust don't. Grouping by
each host's own taxonomy instead does not work: what varies between hosts is not the
spelling but which functions belong together, so `modules/` would stop describing
any port.

## Target languages

C++, C#, Java, C, Go, Rust, JavaScript, TypeScript, Python, Ruby.

## Versioning

Implementations use the current version of each language rather than an old
baseline — check the language's actual current version before writing code. Minimum
supported versions are declared in each port's package manifest.

## Modules

| Module | Functions | Implemented in |
|---|---|---|
| [`io.input`](modules/io-input.md) | `read`, `readln`, `skip_input` | all ten |
| [`io.output`](modules/io-output.md) | `print`, `println` | eight — Python and Ruby omit |
| [`collections`](modules/collections.md) | `counter`, `count`, `count_if`, `reduce_many`, `at`, `sort`, `unique`, `is_sorted`, `transform`, `partition`, `take_while`, `drop_while`, `rotate`, `chunk`, `windows`, `shuffle`, `sample`, `get_or`, `distinct`, `group_by`, `nth_element`, `merge`, `smallest`, `largest`, `chunk_by`, `zip_longest`, `choice` | varies per function |
| [`search`](modules/search.md) | `lower_bound`, `upper_bound`, `binary_search`, `search`, `mismatch` | varies per function |
| [`combinatorics`](modules/combinatorics.md) | `combinations`, `permutations`, `next_permutation`, `prev_permutation` | varies per function |
| [`sets`](modules/sets.md) | `is_subset`, `is_superset`, `is_disjoint`, `symmetric_difference` | Go, C++ and Java |
| [`strings`](modules/strings.md) | `count_substring`, `reverse`, `with_char_at`, `split_n`, `trim`, `trim_start`, `trim_end`, `replace_all`, `replace_first`, `repeat` | varies per function |
| [`math`](modules/math.md) | `sum`, `max`, `min`, `max_by`, `min_by`, `gcd`, `lcm`, `abs`, `idiv`, `sign`, `saturating_add`, `saturating_sub`, `popcount`, `trailing_zeros`, `bit_width`, `minmax`, `mod_pow`, `random_int` | varies per function |
| [`nullish`](modules/nullish.md) | `or_if_null` (spelled with each host's own null word), `or_if_falsy` | all ten |

`reduce_many` and `nullish` are the only parts present in all ten ports. Everything
else is admitted per port under the inclusion rule each module states: a port
implements a function only where its own stdlib has no route to it, or one that is a
trap.

## Language status

| Language | Modules implemented |
|---|---|
| C++ | `io.input` (incl. tuple `read<T1, T2, …>()`), `io.output`, `collections` (`at`, `counter`, `reduce_many`, `unique`, `distinct`, `group_by`, `zip_longest`), `search` — none, `combinatorics` (`combinations`, `permutations`), `sets` (`is_subset`, `is_superset`, `is_disjoint`), `strings` (`count_substring`, `reverse`, `split_n`, `trim`/`trim_start`/`trim_end`, `replace_all`, `replace_first`, `repeat`), `math` (`sum`, `gcd`, `lcm`, `sign`, `mod_pow`), `nullish` (`or_if_nullptr`, `or_if_falsy`) |
| C# | `io.input` (incl. tuple `Read<T1, …, Tn>()`), `io.output`, `collections` (`Counter.Of`, `AggregateMany`, `IsSorted` with or without a comparison, `Windows`, `Transform`, `Sample`, `Merge`, `ChunkBy`, `ZipLongest`), `search` (`LowerBound`, `UpperBound`), `combinatorics` (all four), `strings` (`WithCharAt`, `ReplaceFirst`, `Repeat`, `Reverse`), `math` (`Gcd`/`Lcm` extensions, `Saturating`, `MinMax`, `BitWidth`), `nullish` (`Coalesce.OrIfNull`, `Coalesce.OrIfFalsy`) |
| Go | `io.input` (incl. `Read2`…`Read8`), `io.output`, `collections` (`At`, `Counter`, `Count`, `CountFunc`, `ReduceMany2`…`8`, `Windows`, `Partition`, `TakeWhile`, `DropWhile`, `Transform`, `GetOr`, `Distinct`, `GroupBy`, `NthElement`, `Merge`, `Smallest`/`Largest`, `ChunkBy`, `ZipLongest`), `search` (`Search`, `Mismatch`), `combinatorics` (all four), `sets` (all four), `strings` (`WithCharAt`, `Reverse`), `math` (`Sum`, `SumSeq`, `MaxSeq`/`MinSeq`, `Gcd`, `Lcm`, `Abs`, `Sign`, `SaturatingAdd`/`SaturatingSub`, `MinMax`, `ModPow`), `nullish` (`OrIfNil`, `OrIfFalsy`) |
| Rust | `io.input` (incl. `read_many`), `io.output`, `collections` (`at`, `counter`, `reduce_many!`, `get_or`, `distinct`, `group_by`, `merge`, `smallest`/`largest`, `zip_longest`), `combinatorics` (all four), `math` (`gcd`, `lcm`, `minmax`, `mod_pow`), `nullish` (`or_if_none`, `or_if_falsy`) |
| Java | `io.input`, `io.output`, `collections` (`Counter`, `ReduceMany`, `Elements.at`, `Sequences.isSorted` (with or without a comparator)/`uniqueBy`/`sample`/`nthElement`/`merge`/`smallest`/`largest`/`chunkBy`/`zipLongest`), `search` (`Search.lowerBound`/`upperBound`), `combinatorics` (all four), `sets` (`symmetricDifference`), `strings` (`countSubstring`, `withCharAt`), `math` (`Sum`, `Gcd`, `Lcm`, `Saturating`, `Modular.pow`, `MinMax.of`, `Bits.width`), `nullish` (`orIfNull`, `orIfFalsy`) |
| C | `io.input` (incl. `morfo_read_many`), `io.output`, `collections` (`at`, `count`, `count_if`, `counter`, `reduce_many`, `sort`, `unique`, `unique_by`, `is_sorted`, `transform`, `partition`, `take_while`, `drop_while`, `rotate`, `shuffle`, `sample`, `distinct`, `nth_element`, `merge`, `smallest`/`largest`, `chunk_by`, `choice`, `is_sorted_by`), `search` (all five), `combinatorics` (`next_permutation`, `prev_permutation`), `strings` (`count_substring`, `reverse`, `split_n`), `math` (`sum`, `max`/`min`, `max_by`/`min_by`, `gcd`, `lcm`, `sign`, `saturating_add`/`saturating_sub`, `minmax`, `mod_pow`, `random_int`), `nullish` (`morfo_or_if_nullptr`, `morfo_or_if_nullptr_of`, `morfo_or_if_falsy`) |
| JavaScript | `io.input` (incl. multi-parser `read`), `io.output`, `collections` (`counter`, `count`, `countIf`, `reduceMany`, `sort`, `isSorted`, `transform`, `partition`, `takeWhile`, `dropWhile`, `rotate`, `chunk`, `windows`, `uniqueBy`, `shuffle`, `sample`, `getOr`, `nthElement`, `merge`, `smallest`, `largest`, `chunkBy`, `zipLongest`, `choice`), `search` (`lowerBound`, `upperBound`, `binarySearch`, `search`), `combinatorics` (all four), `strings` (`countSubstring`, `reverse`, `withCharAt`, `splitN`), `math` (`sum`, `max`, `min`, `maxBy`, `minBy`, `gcd`, `lcm`, `idiv`, `popcount`, `trailingZeros`, `minMax`, `modPow`, `randomInt`, `bitWidth`), `nullish` (`orIfNullish`, `orIfFalsy`) |
| TypeScript | same as JavaScript, with typed tuples on `read` and real generics throughout |
| Python | `io.input`, `collections` (`reduce_many`, `count_if`, `unique_by`, `distinct`, `group_by`, `nth_element`), `search` (`binary_search`, `search`, `mismatch`), `strings` (`with_char_at`), `math` (`sign`, `trailing_zeros`, `minmax`), `nullish` (`or_if_none`, `or_if_falsy`); `io.output` omitted |
| Ruby | `io.input`, `collections` (`reduce_many`, `nth_element`, `merge`, `zip_longest`), `math` (`trailing_zeros`), `nullish` (`or_if_nil`, `or_if_falsy`); `io.output` omitted |

## Testing

Each port has a test project of its own, run by `python3 tests/run_all.py` (one port at a
time, on purpose) and by CI. The questions of what a function should do that are still
open, for the author to decide, are in [open-questions.md](open-questions.md).

- **`tests/shared/`** holds one table of cases, about 44 000, from the module docs and from
  reference implementations written apart from every port, and generates native test files
  into all ten. It is what shows the ports agree on the same input.
- **`tests/run_io.py`** runs the fixtures of `tests/shared/io_fixtures.py` through a real
  process in each port, one small driver program each: 91 of them where the reader
  names the type and so owns the grammar of a number, down to 46 in JavaScript and
  TypeScript, where the parser is the caller's. That is how stdin is tested: no injectable reader was added, since
  in C that would be a second `_Generic` family beside every existing one.
- **Each port's own tests** are what the table cannot reach: every overload and type arm,
  laziness, aliasing, the kind of error each failure raises, counted costs and hostile
  input. Slow, clock-based or fuzzing work is under each port's `tests/local/` and outside
  CI: the same goes for `tests/local/mutate.py`, the mutation tester for search, math and
  the tokenizers.
- **`tests/shared/concerns.py`** ties every `Concern` row of `modules/` to a test, or marks
  why it cannot be, and fails CI on a row added without one.

| Port | Tests (09-Nov-2026) |
|---|---|
| C | 27 programs, 205 039 checks, also under ASan/UBSan and `NDEBUG` |
| C++ | 20 programs, 23 718 checks, also under ASan/UBSan and `NDEBUG` |
| C# | 385 tests |
| Java | 294 tests |
| Go | 822 tests and subtests, every package at 100% of statements |
| Rust | 475 tests, doc tests included |
| JavaScript | 812 tests |
| TypeScript | 726 tests |
| Python | 339 tests |
| Ruby | 253 runs, 356 681 assertions |

Coverage is a floor and not the bar: a C macro arm or a C++ template that no test
instantiates does not appear in a coverage report at all.

`tests/run_tests.py` is separate from all of this: it runs *external* HackerRank solutions
written against morfo, checking them against real test data without copying them into this
repo. See [tests/README.md](../tests/README.md).
