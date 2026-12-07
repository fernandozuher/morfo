# morfo — Rust

Ergonomic competitive-programming input reading, plus the `gcd`/`lcm`/`counter`
helpers `std` leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to crates.io yet, so depend on it by path:

```toml
[dependencies]
morfo = { path = "/path/to/morfo/rust" }
```

## 30 seconds

```rust
use morfo::{read, read_n, read_ln, counter, gcd};

let n: usize = read();                 // one token
let arr: Vec<i64> = read_n(n);         // n tokens, may span lines
let line: Vec<i32> = read_ln();        // every token on one line

let freq = counter(arr.iter().copied());
let g: i64 = gcd(arr);
```

Everything is at the crate root, and nowhere else: `use morfo::read_n;`.

Reading is token-based: every function draws from one cursor over stdin, so calls
compose in the order you write them.

## API

### `io.input`

| Function | Signature |
|---|---|
| `read` | `read<T>() -> T` |
| `read_n` | `read_n<C, T>(n: usize) -> C` |
| `read_iter` | `read_iter<T>(n: usize) -> impl Iterator<Item = T>` |
| `read_many` | `read_many<T: ReadTuple>() -> T` — one token per tuple element (2–8) |
| `read_ln` | `read_ln<C, T>() -> C` |
| `read_ln_iter` | `read_ln_iter<T>() -> impl Iterator<Item = T>` |
| `skip_input` | `skip_input()` |
| `skip_input_n` | `skip_input_n(n: usize)` |
| `skip_input_ln` | `skip_input_ln()` |

`T: FromStr` with `T::Err: Debug` throughout; the collecting forms add
`C: FromIterator<T>`.

You rarely need the turbofish on the collecting forms — the container annotation
drives inference, so `let v: Vec<i32> = read_n(5);` resolves both `C` and `T`. The
`_iter` forms have no container to infer from, hence `read_iter::<i32>(5)`.

### `io.output`

| Function | Signature |
|---|---|
| `print` | `print<T: Display>(values: &[T])` — one line, space-separated |
| `print_sep` | `print_sep<T: Display>(values: &[T], sep: &str)` |
| `println` | `println<I: IntoIterator>(values: I)`, `I::Item: Display` — one element per line |

### `collections`

| Function | Signature |
|---|---|
| `at` | `at<T>(values: &[T], index: isize) -> &T` — negative counts from the end |
| `counter` | `counter<T, I>(values: I) -> HashMap<T, usize>` |
| `group_by` | `group_by<T, K, I, F>(values: I, key: F) -> HashMap<K, Vec<T>>` — `F: FnMut(&T) -> K` |
| `distinct` | `distinct<T, I>(values: I) -> Vec<T>` — `T: Eq + Hash + Clone`, first of each kept in order |
| `reduce_many!` | `reduce_many!(iter, op, seed, …)` — N folds in one pass (2–8) |
| `get_or` | `get_or<K, Q, V, S>(m: &HashMap<K, V, S>, key: &Q, fallback: V) -> V` |
| `merge` | `merge<T: Ord, A, B>(a: A, b: B) -> Vec<T>` — `A`, `B: IntoIterator<Item = T>`, both sorted ascending; ties from `a` first |
| `smallest` | `smallest<T: Ord + Clone>(values: &[T], k: usize) -> Vec<T>` — ascending |
| `largest` | `largest<T: Ord + Clone>(values: &[T], k: usize) -> Vec<T>` — descending |
| `zip_longest` | `zip_longest<T: Clone, A, B>(a: A, b: B, fill: T) -> Vec<(T, T)>` — until the longer ends |

### `combinatorics`

| Function | Signature |
|---|---|
| `combinations` | `combinations<T: Clone>(values: &[T], r: usize) -> Combinations<'_, T>`, an `Iterator<Item = Vec<T>>` |
| `permutations` | `permutations<T: Clone>(values: &[T], r: usize) -> Permutations<'_, T>`, an `Iterator<Item = Vec<T>>` |
| `next_permutation` | `next_permutation<T: Ord>(values: &mut [T]) -> bool` |
| `prev_permutation` | `prev_permutation<T: Ord>(values: &mut [T]) -> bool` |

The two generators are lazy and yield a fresh `Vec` per selection, by position and
not by value. The two in-place steps wrap to the other end and return `false` when
there is no next (or previous) arrangement, so a `while` loop over every one of them
terminates.

### `math`

| Function | Signature |
|---|---|
| `gcd` | `gcd<T: Integer, I: IntoIterator<Item = T>>(values: I) -> T` |
| `lcm` | `lcm<T: Integer, I: IntoIterator<Item = T>>(values: I) -> T` |
| `minmax` | `minmax<T: Ord + Clone, I: IntoIterator<Item = T>>(values: I) -> Option<(T, T)>` |
| `mod_pow` | `mod_pow<T: ModPow>(base: T, exp: T, modulus: T) -> T` |
| `Integer` | the trait `gcd` and `lcm` fold over — every primitive integer type; sealed |
| `ModPow` | the trait `mod_pow` works over — every primitive integer up to 64 bits; sealed |

### `nullish`

| Function | Signature |
|---|---|
| `or_if_none` | `or_if_none<T: Clone>(values: &[Option<T>]) -> Option<T>` |
| `or_if_falsy` | `or_if_falsy<T: Clone + Default + PartialEq>(values: &[T]) -> T` |

Rust takes a slice rather than a variadic argument list, having no variadics.

## Notes

- **Names carry a word boundary the C++ port does not.** `read_ln`, not `readln`;
  `BufRead::read_line` settled that spelling in Rust, and matching the host beats
  matching the other ports. Same reasoning gives Java `readLn`.
- **`reduce_many!` is a macro**, not a function, because it takes a variable number
  of heterogeneous accumulator types.
- **Reading panics** on end of input and on a token that does not parse. That is the
  idiomatic failure for this library's use; there is no `Result`-returning variant.
- **A numeric token is what `from_str` takes, bar one case.** That is the grammar
  the ports share ([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)):
  decimal digits with a sign, and for a float a point, an exponent, or `inf`,
  `infinity` or `nan` in any case. The one case is a number past the largest `f64`
  or `f32`: `"1e400".parse::<f64>()` is infinity, and `read::<f64>()` panics on it,
  as on an integer out of range.
- **Inputs are taken by value**: `counter`, `distinct`, `group_by`, `gcd`, `lcm`,
  `merge`, `minmax` and `zip_longest` take an `IntoIterator`, so a borrowed slice
  passes `.iter().copied()` or `.cloned()`.
- **`Integer` and `ModPow` are sealed.** They name which integers `gcd`, `lcm` and
  `mod_pow` take, as a bound to write; neither can be implemented for another type.
- **`permutations` always takes `r`.** Rust has no default arguments, so every full
  ordering is `permutations(values, values.len())`.
- **`read` composes with `std::io::stdin()` used directly.** A token is scanned from
  stdin's own buffer, and the lock is not held while it is parsed. A token ends at
  a space, a tab, `\r` or `\n`, and that one byte is consumed with it.

What each function does at its edges (ties, an empty input, a value past the type,
what panics) is in its doc comment, which `cargo doc --open` shows, and in
[docs/modules/](../docs/modules).

## Development

What CI runs, from this directory:

```bash
cargo build --all-targets
cargo test                                   # tests/ and the doc tests
cargo build --quiet --example iodriver && python3 ../tests/run_io.py rust
cargo clippy --all-targets -- -D warnings
cargo fmt --check
RUSTDOCFLAGS="-D warnings" cargo doc --no-deps
cargo run --example basic < input.txt
```
