# morfo

[![CI](https://github.com/fernandozuher/morfo/actions/workflows/ci.yml/badge.svg)](https://github.com/fernandozuher/morfo/actions/workflows/ci.yml)

**One standard-library companion, ten languages, one API.**

morfo gives the same abstractions the same shape across C++, C#, Java, C, Go, Rust,
JavaScript, TypeScript, Python and Ruby, so knowledge of the API transfers between
languages instead of being relearned in each one.

It exists for competitive-programming-style code: reading stdin, folding
collections, and the handful of helpers most standard libraries leave out.

## Install

Nothing is published to a package registry yet. Every port installs from a checkout
today; see its own README for the exact command.

| Language | README | Install |
|---|---|---|
| C++ | [cplusplus/](cplusplus/README.md) | CMake subdirectory |
| C# | [csharp/](csharp/README.md) | project reference |
| Java | [java/](java/README.md) | `./gradlew :lib:publishToMavenLocal` |
| C | [c/](c/README.md) | CMake, then `-I` and `-lmorfo` |
| Go | [go/](go/README.md) | `go get github.com/fernandozuher/morfo/go` |
| Rust | [rust/](rust/README.md) | path dependency |
| JavaScript | [javascript/](javascript/README.md) | `npm install <path>` (`morfo-js`) |
| TypeScript | [typescript/](typescript/README.md) | `npm install <path>` (`morfo`) |
| Python | [python/](python/README.md) | `pip install <path>` |
| Ruby | [ruby/](ruby/README.md) | `gem "morfo", path:` |

## 30 seconds

Read a count, read that many numbers, print their sum — in three languages:

```python
n = morfo.read(int)
arr = morfo.read(int, n)
print(sum(arr))
```

```rust
let n: usize = morfo::read();
let arr: Vec<i64> = morfo::read_n(n);
println!("{}", arr.iter().sum::<i64>());
```

```cpp
int n = morfo::read();
std::vector<int> arr = morfo::read(n);
std::println("{}", morfo::sum(arr));
```

Reading is token-based everywhere: one cursor over stdin, so calls compose in the
order you write them.

## Modules

| Module | Functions | Where |
|---|---|---|
| `io.input` | `read`, `readln`, `skip_input` | all ten ports |
| `io.output` | `print`, `println` | eight — Python and Ruby already spell it |
| `collections` | `counter`, `count`, `count_if`, `reduce_many`, `at`, `sort`, `unique`, `is_sorted`, `transform`, `partition`, `take_while`, `drop_while`, `rotate`, `chunk`, `windows`, `shuffle`, `sample`, `get_or`, `distinct`, `group_by`, `nth_element`, `merge`, `smallest`, `largest`, `chunk_by`, `zip_longest`, `choice` | varies |
| `search` | `lower_bound`, `upper_bound`, `binary_search`, `search`, `mismatch` | varies |
| `combinatorics` | `combinations`, `permutations`, `next_permutation`, `prev_permutation` | varies |
| `sets` | `is_subset`, `is_superset`, `is_disjoint`, `symmetric_difference` | Go, C++, Java |
| `strings` | `count_substring`, `reverse`, `with_char_at`, `split_n`, `trim`, `trim_start`, `trim_end`, `replace_all`, `replace_first`, `repeat` | varies |
| `math` | `sum`, `max`, `min`, `max_by`, `min_by`, `gcd`, `lcm`, `abs`, `idiv`, `sign`, `saturating_add`, `saturating_sub`, `popcount`, `trailing_zeros`, `bit_width`, `minmax`, `pow`, `mod_pow`, `random_int` | varies |
| `nullish` | `or_if_null` (each host's own null word), `or_if_falsy` | all ten ports |

A port implements a function only where its own stdlib has no route to it, or one
that is a trap — so the parity tables are mostly deliberate omissions. Signature
tables and the reasoning per port are in [`docs/`](docs/architecture.md).

## Why the ports differ where they do

The interesting part is not the code that is identical across ports; it is the code
that cannot be. Three representative cases:

- **`readln` is not spelled the same everywhere.** `readLn` in Java and C#,
  `read_ln` in Rust, `readln` in C++ and Python. Each follows its host's own word
  boundary — `BufferedReader.readLine`, `BufRead::read_line` — because matching the
  host beats matching the other ports.
- **`sum` widens in C and not elsewhere.** `morfo_sum` on an `int` array returns
  `long long`, so it cannot overflow; `morfo::sum` and Go's `Sum` return the element
  type and can. C's `_Generic` can name a wider return per arm; a C++ or Go generic
  would have to invent one.
- **`counter` is missing from Python and Ruby, and is a sorted array in C.**
  `Counter` and `tally` already are it; C has no stdlib hash map, and shipping one is
  a bigger commitment than the rest of that port makes, so `morfo_counter` returns
  `{value, count}` pairs sorted by value.

## Tests

```
python3 tests/run_all.py
```

runs every port's tests one after another, CI runs the same suites, and each port also
has its own command (see `tests/run_all.py`). Three layers:

- **The shared cases** in `tests/shared/`: one table of expected answers, generated into
  native test files in all ten ports, about 44 000 cases from the module docs and from
  reference implementations, exhaustive over small inputs and seeded at random beyond them.
  It is what shows the ports agree.
- **Input and output through a real process**: `tests/run_io.py` runs 47 fixtures (no final
  newline, CRLF, end of input mid-read, a token that does not parse, values that fill the
  type, very long tokens) through a small program in each port.
- **Each port's own tests**: every overload and type arm, laziness, aliasing, the kind of
  error each failure raises, the counted cost of each function that states one, and
  hostile input.

Every `Concern` row of `docs/modules/*.md` is tied to a test, or marked with why it cannot
be, by `tests/shared/concerns.py`. `tests/run_tests.py` runs external HackerRank solutions
written against morfo; see [tests/README.md](tests/README.md). The questions of what a
function should do that are still open are in
[docs/open-questions.md](docs/open-questions.md). See
[architecture.md](docs/architecture.md#testing) for the numbers.

## Roadmap

- Tag `v0.1.0`, the first version, when the first review ends. Until then, names and
  signatures may change.
- Publish each port to its language's registry.

## License

MIT, see [LICENSE](LICENSE).

No person has approved the code yet. A first review is under way, one port at a
time, and names and signatures may change until it ends: see
[docs/CONTRIBUTING.md](docs/CONTRIBUTING.md).
