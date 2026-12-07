# morfo — C

Ergonomic competitive-programming input reading, plus the collections, search,
combinatorics, math and string helpers C has no route to at all.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

No package manager, and nothing is installed. Build the static library, then point
the compiler at `include/` and the linker at the folder the build left `libmorfo.a`
in:

```bash
cmake --preset gcc
cmake --build --preset gcc
```

```bash
cc -std=c23 -I/path/to/morfo/c/MorfoLibrary/include solution.c -L/path/to/morfo/c/build/gcc/MorfoLibrary -lmorfo
```

Requires C23 — `morfo_reduce_many` uses `auto` type inference, and `morfo_lcm` and
the saturating pair use `<stdckdint.h>`. Built and tested with GCC and Clang.

## 30 seconds

```c
#include "morfo/io.h"
#include "morfo/math.h"

int n = morfo_read(int);                    // one token
int *arr = morfo_read_n_alloc(int, n);      // n tokens, heap
size_t len;
int *line = morfo_readln(int, &len);        // every token on one line

printf("%lld\n", morfo_sum(arr, (size_t)n));
morfo_println(line, len);

free(arr);
free(line);
```

Reading is token-based: every macro draws from one cursor over stdin, so calls
compose in the order you write them.

## API

Every entry point is a `_Generic` macro, bar the three string functions, which take
a `char *` and so have nothing to dispatch on. `morfo/io.h`, `morfo/math.h`,
`morfo/collections.h`, `morfo/search.h`, `morfo/combinatorics.h` and
`morfo/strings.h` are umbrella headers — `morfo/search.h` doubles as the header for
`morfo_search` itself, the module and one of its functions sharing a name.

### `io.input` — `morfo/read.h`, `readln.h`, `skip_input.h`, `skip_input_ln.h`

| Macro | Description |
|---|---|
| `morfo_read(T)` | one token as `T` — `int`, `long`, `long long`, `double`, `float`, `char *` |
| `morfo_read_many(&a, &b, …)` | one token per pointer, 2–8 |
| `morfo_read_n(out, n)` | `n` tokens into a caller-owned array |
| `morfo_read_n_alloc(T, n)` | `n` tokens, heap-allocated — **caller frees** |
| `morfo_readln(T, &len)` | one line, split, heap-allocated — **caller frees**; `char *` gives a `char **`, each string freed before the array |
| `morfo_skip_input()`, `morfo_skip_input_n(n)`, `morfo_skip_input_ln()` | discard |

`morfo_read(char *)` and `morfo_read_many` with a `char **` also transfer ownership.

### `io.output` — `morfo/print.h`

`morfo_print(v, n)`, `morfo_print_sep(v, n, sep)`, `morfo_println(v, n)`. A `double` or
a `float` is written as the shortest text that reads back, with no exponent (`0.1`,
`1234567`); for a fixed number of places, use `printf`. An array of C strings prints
whether its strings are `char *` or `const char *`, an array of literals included.

### `collections` — `morfo/collections.h`

| Macro | Description |
|---|---|
| `morfo_at(v, n, i)` | negative index counts from the end; an lvalue |
| `morfo_count(v, n, target)` | occurrences of one value |
| `morfo_count_if(v, n, pred)` | values satisfying a function pointer |
| `morfo_sort(v, n)` | ascending, in place |
| `morfo_unique(v, n)` | adjacent dedupe in place, returns the new length |
| `morfo_distinct(v, n)` | every duplicate removed in place, first occurrences kept in order; returns the new length |
| `morfo_unique_by(v, n, key)` | the same, comparing `key(x)` |
| `morfo_counter(v, n, &len)` | every value's frequency, sorted by value — **caller frees** |
| `morfo_counter_get(entries, len, x)` | one value's count, by binary search over them |
| `morfo_is_sorted(v, n)` | whether it is already ascending |
| `morfo_is_sorted_by(v, n, cmp)` | whether it is in `cmp`'s order — the comparator `morfo_max_by` takes |
| `morfo_nth_element(v, n, k)` | puts the `k`-th smallest at `v[k]` and returns it; **requires `k < n`** |
| `morfo_smallest(v, n, k, out)`, `morfo_largest(v, n, k, out)` | the `k` smallest ascending, the `k` largest descending, into a caller's buffer; input untouched; returns `min(k, n)` |
| `morfo_merge(a, n, b, m, out)` | two sorted arrays into one, stable, into a caller's buffer of `n + m`; returns `n + m` |
| `morfo_chunk_by(v, n, same, starts)` | the runs `same(a, b)` keeps together; returns how many, each one's first index into a caller's `starts` of `n` |
| `morfo_transform(v, n, f)` | apply `f` to every element, in place; returns `v` |
| `morfo_partition(v, n, pred)` | stable, in place; returns how many were kept |
| `morfo_take_while(v, n, pred)`, `morfo_drop_while(v, n, pred)` | the leading run's length |
| `morfo_rotate(v, n, k)` | move the front to the back, in place; `k` may be negative |
| `morfo_shuffle(v, n)` | uniform random order, in place |
| `morfo_sample(v, n, out, k)` | `k` elements without replacement, into a caller's buffer |
| `morfo_choice(v, n)` | one element, uniformly; **requires `n > 0`** |
| `morfo_reduce_many(v, n, op, &acc, …)` | N folds in one pass, through out-params |

### `math` — `morfo/math.h`

| Macro | Description |
|---|---|
| `morfo_sum(v, n)` | **widens** — `long long` for integers, `double` for floats, summed exactly |
| `morfo_max(v, n)`, `morfo_min(v, n)` | element type; **require `n > 0`** |
| `morfo_minmax(v, n)` | both in one pass, as a struct with `.min` and `.max`; **requires `n > 0`** |
| `morfo_max_of(…)`, `morfo_min_of(…)` | 2–8 separate values, inlined |
| `morfo_gcd(v, n)`, `morfo_lcm(v, n)` | folds over `int`, `long`, `long long` |
| `morfo_max_by(v, n, cmp)`, `morfo_min_by(v, n, cmp)` | by a comparator; **require `n > 0`** |
| `morfo_sign(n)` | -1, 0 or 1, without a branch |
| `morfo_saturating_add(a, b)`, `morfo_saturating_sub(a, b)` | clamp at the type's bounds |
| `morfo_mod_pow(base, exp, mod)` | `base` to the `exp` modulo `mod`, in `[0, mod)`; never overflows |
| `morfo_random_int(n)` | uniform in `[0, n)`, unbiased, in `n`'s type; **requires `n >= 1`** |

### `search` — `morfo/search.h`

| Macro | Description |
|---|---|
| `morfo_lower_bound(v, n, x)` | first position not before `x`, in a sorted array |
| `morfo_upper_bound(v, n, x)` | first position after `x`; the two bracket the equal run |
| `morfo_binary_search(v, n, x)` | whether `x` is in a sorted array, as a `bool` |
| `morfo_search(v, n, sub, m)` | where a subsequence begins; **`n` when absent** |
| `morfo_mismatch(a, n, b, m)` | where two arrays first differ — their common prefix length |

### `combinatorics` — `morfo/combinatorics.h`

| Macro | Description |
|---|---|
| `morfo_next_permutation(v, n)` | next arrangement in lexicographic order, in place |
| `morfo_prev_permutation(v, n)` | the previous one; both report `false` on the wrap |

### `strings` — `morfo/strings.h`

| Function | Description |
|---|---|
| `morfo_count_substring(s, sub)` | non-overlapping occurrences; an empty `sub` counts 0 |
| `morfo_reverse(s)` | in place, returns `s` |
| `morfo_split_n(s, sep, n, parts)` | at most `n` pieces, the last holding the rest; in place, `'\0'` over each separator split on, the pieces' starts into a caller's `parts` of `n`; returns the count |

### `nullish` — `morfo/nullish.h`

| Macro | Description |
|---|---|
| `morfo_or_if_nullptr(values, count)` | first non-`nullptr` in a `void **` array |
| `morfo_or_if_nullptr_of(…)` | first non-`nullptr` of 1 or more pointers |
| `morfo_or_if_falsy(…)` | first truthy of 2–8; of text, `char *` when every argument is and `const char *` when one is not |

## Notes

- **The types are a closed set**: `int`, `long`, `long long`, `double` and `float`.
  No macro has a `short`, `signed char` or unsigned arm but
  `morfo_saturating_add`/`_sub`, which take the three unsigned integer types too; a
  `size_t` or a `uint64_t` is converted at the call site. `morfo_gcd`, `morfo_lcm` and
  `morfo_mod_pow` take the three integer types only.
- **Text is a `char` arm, where a function has one.** The ones that compare, count
  or move elements take a `char *`: `morfo_count`, `morfo_count_if`,
  `morfo_counter`, `morfo_is_sorted`, `morfo_max_by`, `morfo_min_by`,
  `morfo_unique_by`, `morfo_chunk_by`, `morfo_transform`, `morfo_partition`,
  `morfo_take_while`, `morfo_drop_while`, `morfo_rotate`, `morfo_shuffle`,
  `morfo_sample`, `morfo_choice`, the three of `morfo/search.h` over a sorted array,
  `morfo_search`, `morfo_mismatch` and the two permutation steps. The ones that
  order by value do not: `morfo_sort`, `morfo_unique`, `morfo_distinct`,
  `morfo_merge`, `morfo_nth_element`, `morfo_smallest`, `morfo_largest`, and the
  folds of `morfo/math.h`.
- **What you free**: the result of `morfo_read_n_alloc`, `morfo_readln`,
  `morfo_counter`, `morfo_read(char *)` and a `char **` of `morfo_read_many`. A
  `morfo_readln(char *, &len)` is an array of strings: free each, then the array.
  An empty result is `nullptr`, so `nullptr` means empty, not failure. Those
  declarations are `[[nodiscard]]`, as are `morfo_unique`, `morfo_unique_by`,
  `morfo_distinct` and `morfo_partition`, whose answer is the new length.
- **Every failure ends the process** with a message on stderr: end of input, a token
  that does not parse as the requested type, a token out of range for it, an
  allocation failure, and a size that is not representable. There is no error return.
  C has no exceptions, and threading a code through every read would reshape every
  signature; this is the one place morfo takes a decision out of the caller's hands.
- **Preconditions are asserted in debug builds**, and undefined with `NDEBUG`:
  `n > 0` for `morfo_max`, `morfo_min`, `morfo_minmax`, `morfo_max_by`,
  `morfo_min_by` and `morfo_choice`; `k < n` for `morfo_nth_element`; `n >= 1` for
  `morfo_random_int`; `mod >= 1` and `exp >= 0` for `morfo_mod_pow`; a non-empty `sep`
  and `n > 0` for `morfo_split_n`.
- **Every argument to `morfo_max_of` and `morfo_or_if_falsy` converts to the first one's
  type**, since that is what `_Generic` dispatches on. `morfo_max_of(1, 2.5)` is `2`.
  `morfo_mod_pow` dispatches on `base`, so give it the widest type of the three.
  `morfo_or_if_falsy` of text is a `char *` when every argument is one, and a
  `const char *` when any is.
- **A numeric token is decimal**, by the one grammar the ports share
  ([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)):
  `0x10`, `0x1p3` and `nan(abc)`, which `strtod` takes, are refused, and a number
  out of range for its type is a failure, not a wrapped value.
- **The readers keep no buffer of their own.** They read through `stdin`, so a
  `scanf` or a `getchar` of yours carries on from the byte after the one that ended
  the last token or line.
- **`rand()` is yours to seed.** `morfo_shuffle`, `morfo_sample`, `morfo_choice` and
  `morfo_random_int` draw from the host's `rand()` and never call `srand`, so they
  give the same answers on every run until you do:

  ```c
  #include <stdlib.h>
  #include <time.h>

  srand((unsigned)time(nullptr));   // once, before the first draw
  morfo_shuffle(deck, 52);
  ```

  None of the four is for anywhere unpredictability matters.
- **`morfo_sign` of a `char` follows the platform's `char`.** Where `char` is
  unsigned (Linux on ARM) a `char` over 127 is positive and its sign is 1; where it
  is signed (x86, macOS) the same byte is negative and its sign is -1. Use
  `signed char` arithmetic, or an `int`, where that matters.
- **`morfo_search` reports `n` when the subsequence is absent**, not -1: results here
  are `size_t`, which has no negative to spell. `morfo_mismatch` is total the same
  way — equal arrays give their common length, never -1.

How each function is built and what it costs (the sorted array behind
`morfo_counter`, the introselect of `morfo_nth_element`, the 128-bit products of
`morfo_mod_pow`, the rejection draw of the random four, why `morfo_sum` widens) is
in [docs/modules/](../docs/modules), a file to a module.

## Development

```bash
cmake --preset gcc && cmake --build --preset gcc
ctest --test-dir build/gcc --output-on-failure    # the suite, one program per file in tests/
```

```bash
cmake --preset asan          # ASan + UBSan
cmake --build --preset asan
ctest --test-dir build/asan --output-on-failure
```

The library builds clean under `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`;
those are on for its own sources and not forced on consumers.
