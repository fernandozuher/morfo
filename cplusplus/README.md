# morfo — C++

Ergonomic competitive-programming input reading, plus the collections, math and
nullish helpers that the standard library either lacks or spells as ceremony.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

Targets C++26 and is written as named modules (`import morfo;`), not headers.

## Install

No package manager. Add the library to your CMake build — the whole `CMakeLists.txt`,
since the library does `import std;` and three of these lines are what make that
build:

```cmake
cmake_minimum_required(VERSION 3.28)

# Before project(): it sets the gate CMake still keeps `import std;` behind.
include(/path/to/morfo/cplusplus/cmake/ImportStd.cmake)
project(solution CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)    # builds the `std` module the library imports

add_subdirectory(/path/to/morfo/cplusplus/MorfoLibrary morfo)

add_executable(solution solution.cpp)
target_link_libraries(solution PRIVATE morfo)
```

```bash
cmake -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -S . -B build && cmake --build build
```

Getting a toolchain that compiles named modules with `import std;` is the fiddly
part — see [BUILDING.md](BUILDING.md), which also has the flags Clang needs.

## 30 seconds

```cpp
import std;
import morfo;

int main()
{
    int n = morfo::read();                    // one token
    std::vector<int> arr = morfo::read(n);    // n tokens
    std::vector<int> line = morfo::readln();  // one line

    const auto freq = morfo::counter(arr);
    morfo::println(std::vector{morfo::sum(arr), morfo::gcd(arr)});
}
```

Reading is token-based: every function draws from one cursor over the stream, so
calls compose in the order you write them.

## API

Everything is in namespace `morfo`, exported by the `morfo` module. Every input and
output function takes a stream parameter defaulting to `std::cin` / `std::cout`.

### `io.input`

| Function | Description |
|---|---|
| `read<T>()` | one token |
| `read<T1, T2, …>()` | one token per type argument, as a `std::tuple` (2–8) |
| `read(n)` | `n` tokens, deduced from the target |
| `read<T>(n)`, `read<C>(n)` | `n` tokens as a range or a container |
| `readln<T>()` | one line, split — a lazy `line_view` |
| `readln<C>()` | one line, split, into a container |
| `skip_input()`, `skip_input(n)`, `skip_input_ln()` | discard |

Reading past end of input, or a token that does not parse, throws
`std::runtime_error`, whose `what()` says which and names the token.

A numeric token follows the one grammar the ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)), the same under libstdc++ and
libc++: a sign and decimal digits for an integer, with no `-` for an unsigned type;
digits with an optional point and exponent, or `inf`, `infinity` or `nan` in any
case, for a floating-point type. A number out of range throws, `1e400` as a
`double` included. A stream whose base or locale the caller changed (`std::hex`,
`imbue`) is read by `>>` instead, as the caller asked.

### `io.output`

`print(range, sep = " ")` and `println(range)`. A `double` is written as the shortest
text that reads back, with no exponent (`0.1`, `1234567`), unless the stream's float
format or precision has been set, which is then obeyed.

### `collections`

| Function | Description |
|---|---|
| `at(range, index)` | negative index counts from the end; throws `std::out_of_range` |
| `counter(range)`, `counter<Map>(range)` | frequency map |
| `group_by(range, key)`, `group_by<Map>(range, key)` | each key mapped to the elements that produced it, in input order |
| `distinct(range)` | a new `std::vector`, every duplicate removed, the first of each kept in order |
| `reduce_many(range, op, seed, …)` | N folds in one pass, as a `std::tuple` |
| `unique(container&)` | adjacent dedupe **and erase**, returns the container |
| `zip_longest(a, b, fill)` | a `std::vector<std::pair<T, T>>` until the longer range ends, the shorter side filled |

### `sets`

Relations between two sets, on any set spelling `contains` — `std::set`,
`std::unordered_set`, `std::flat_set`. Nothing is allocated and each stops at the
first counterexample.

| Function | Description |
|---|---|
| `is_subset(s, other)` | every element of `s` is in `other` |
| `is_superset(s, other)` | the mirror — `s` holds every element of `other` |
| `is_disjoint(s, other)` | they share no element |

### `combinatorics`

| Function | Description |
|---|---|
| `combinations(range, r)` | every unordered selection of `r` elements, lazily |
| `permutations(range, r)`, `permutations(range)` | every ordered selection; `r` defaults to the whole input |

Both hand back a single-pass range of `std::vector<T>`, selecting **by position**
in lexicographic order — the input is never sorted and duplicates are never
eliminated, as in `itertools`. `r == 0` yields one empty selection, `r > n` yields
nothing, and a negative `r` throws `std::invalid_argument`.

### `strings`

Every function takes `std::string_view`, so a `std::string`, a literal and a view
all pass, and every one but `count_substring` hands back a new `std::string`.

| Function | Description |
|---|---|
| `count_substring(s, sub)` | non-overlapping occurrences, as `std::size_t`; **0** for an empty `sub` |
| `split_n(s, sep, n)` | at most `n` pieces as a `std::vector<std::string>`, the last holding the rest unsplit |
| `trim(s)`, `trim_start(s)`, `trim_end(s)` | without the ASCII whitespace at both ends, the start, the end |
| `replace_all(s, old, nw)` | every occurrence of `old` replaced, left to right |
| `replace_first(s, old, nw)` | the first occurrence replaced, or a copy where there is none |
| `repeat(s, n)` | `s` written `n` times |
| `reverse(s)` | backwards by UTF-8 code point |

`split_n` with an empty `sep` or `n == 0`, and either replace with an empty `old`,
throw `std::invalid_argument`.

### `math`

`sum(range)`, `gcd(range)`, `lcm(range)`, `sign(n)`, `mod_pow(base, exp, mod)`.

### `nullish`

`or_if_nullptr(v, fallback, ...)` — pointers and `std::optional`, two arguments or more.
`or_if_falsy(v, fallback, ...)` — two arguments or more.

## Notes

What is here is what C++ adds to [docs/modules/](../docs/modules), where each
function's behaviour at its edges is written once for the ten ports.

- **`read()` with no explicit type returns a proxy** that converts to whatever it is
  assigned to, and reads its token then. It converts where it is made:
  `auto p = morfo::read();` reads nothing, and `p` does not convert while it has a
  name. Beware brace-init with `std::string`: `std::string s{morfo::read()}`
  picks the initializer-list constructor. Use `=` or name the type.
- **A read that fails throws `std::runtime_error`**: the input is a condition of the
  run, not a bug of the caller's. `what()` is one of `morfo: end of input while
  reading a token` (or `a line`, or `skipping a token`) and `morfo: cannot parse
  "12x" from input`. A token the stream's own `>>` reads (a `bool`, a type of
  yours, a number where you set the stream's base or locale) is not morfo's to
  name: `morfo: cannot parse a token from input`.
- **`std::cin` is as you left it.** morfo reads through the stream it is given and
  sets nothing on it; for a large input, `std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);` at the top of `main` is yours to write, as in any program
  that reads `std::cin`.
- **A result that must be used is `[[nodiscard]]`**: every function that returns a
  value and changes nothing. `morfo::distinct(v);` as a statement is a warning,
  and so is a `morfo::read<int>();` whose token is dropped, which is what
  `skip_input()` is for. `unique` is the exception: it erases in place and returns
  its argument.
- **What can be a constant is `constexpr`**: the strings functions, `sum`, `gcd`,
  `lcm`, `sign`, `mod_pow`, `or_if_falsy`, `or_if_nullptr`, `at`, `unique`,
  `zip_longest`, `reduce_many` and the three set predicates. `counter`, `distinct`
  and `group_by` fill a hash table and the readers a stream, which are not.
- **`unique` erases**, unlike `std::unique`, which returns an iterator and removes
  nothing. Forgetting the follow-up `erase` is the idiom this exists to fix.
  `distinct` is the other function: every repeat removed wherever it sits, into a
  new vector.
- **`at` returns a reference into the range.** Binding it to `auto` from an rvalue
  range leaves it dangling once the temporary dies.
- **`readln<T>()` returns an input range**, not a forward range, so it can be
  iterated once; `combinations` and `permutations` are single-pass too.
  `view_interface`'s `empty()`, `front()` and `operator bool` are constrained out
  and will not compile.
- **`sum` does not widen**, unlike the C port: it returns the element type, so
  summing a large `int` range can overflow. A C++ generic has no way to name a wider
  type per element type the way C's `_Generic` arms do.
- **`is_subset` is not `std::ranges::includes`**, which needs both ranges sorted
  and reads its arguments the other way round. The size test each predicate opens
  with assumes a set's elements are distinct, so a `std::multiset` holding
  duplicates is judged by size rather than by cardinality.
- **`group_by` is not `std::views::chunk_by`**, which groups consecutive runs. The
  default map is unordered; `group_by<std::map<K, std::vector<T>>>` gives sorted
  keys.
- **`reverse` is not `std::ranges::reverse`**, which reverses bytes and breaks every
  character past ASCII.
- **This port can be handed a fixture** — every function takes an `std::istream&` —
  which makes it one of two that are testable without a subprocess.
- **The interface units are `.ixx`**, which is a name only: CMake compiles what the
  target's `CXX_MODULES` file set lists, whatever it is called, so Clang and GCC
  build them as they would a `.cppm`.

## Development

```bash
cmake --preset clang && cmake --build --preset clang
ctest --test-dir build/clang --output-on-failure    # the suite, one program per file in tests/
./build/clang/MorfoClient/MorfoClient < input.txt
```

`--preset gcc` builds and tests the same under GCC 16 and libstdc++, in `build/gcc`.
