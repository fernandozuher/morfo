# Module: `strings`

Operations on text the host leaves to a round trip through some other type, or does
not ship at all. Reads no input — compose it with [`io.input`](io-input.md).

| | |
|---|---|
| `count_substring` | how many times one string occurs in another |
| `reverse` | the string, backwards |
| `with_char_at` | the string with one position replaced |
| `split_n` | split into at most n pieces |
| `trim`, `trim_start`, `trim_end` | without the whitespace at the ends — C++ only |
| `replace_all`, `replace_first` | every occurrence replaced, or the first |
| `repeat` | the string written n times |

This module stays deliberately small. Formatting, casing and searching are shipped by
all ten hosts. Splitting, trimming, replacing and repeating are shipped by most, and
morfo takes them only for the hosts with a hole: C++ has no trim, no replace-all and no
repeat, C# no replace-once and no repeat, and JavaScript's split with a limit throws the
rest of the string away. The rest is the handful of operations where a language's string
is immutable, or has no length in characters, and the caller pays for a conversion.

**The inclusion rule**, as in [math.md](math.md).

## `count_substring`

How many **non-overlapping** occurrences of `sub` appear in `s`, scanning left to
right. `count_substring("aaa", "aa")` is 1, not 2 — the same answer Python's
`str.count`, Go's `strings.Count` and Rust's `matches(…).count()` give.

| Language | Call | Result |
|---|---|---|
| C | `morfo_count_substring(s, sub)` | `size_t` |
| C++ | `count_substring(s, sub)` | `std::size_t` |
| Java | `Strings.countSubstring(s, sub)` | `int` |
| JavaScript | `countSubstring(s, sub)` | `number` |
| TypeScript | `countSubstring(s: string, sub: string): number` | `number` |
| Go | *(omitted — `strings.Count`)* | — |
| Rust | *(omitted — `s.matches(sub).count()`)* | — |
| C# | *(omitted — `MemoryExtensions.Count`)* | — |
| Python | *(omitted — `str.count`)* | — |
| Ruby | *(omitted — `s.scan(sub).size`)* | — |

| Concern | Decision |
|---|---|
| empty `sub` | **0**, not `len(s) + 1` — the empty string occurs everywhere, which is a count nobody wants; Go and Python answer `len+1` here, and this deliberately does not |
| `sub` longer than `s` | 0 |
| overlap | never counted; the scan resumes past the match |
| unit | bytes in C, code units in Java and JS/TS, `char` in C++ — the host's own string element, never graphemes |
| cost | O(n·m) worst case, O(1) space |

**The name is `count_substring`, not `count`.** `count` is already taken in
[collections.md](collections.md), where it counts elements of a sequence equal to a
value — and a string *is* a sequence of characters in most of these hosts, so
`count(s, sub)` would be one name for two operations distinguished only by whether
the second argument happens to be one character long. The longer name is the price
of not shipping that.

**Java qualifies for a regex.** The idiom is
`Pattern.compile(Pattern.quote(sub)).matcher(s).results().count()`: a compiled
pattern, an escape, and a stream, to count a literal. JS and TS qualify for
`s.split(sub).length - 1`, which allocates every piece of the string to count the
gaps between them, and answers 0 for an empty `s` only by accident. C's `strstr`
loop is the classic off-by-`strlen` trap.

## `reverse`

The string with its characters in the opposite order, as a new string. Never in
place, since six of the ten have immutable strings.

| Language | Call |
|---|---|
| C | `morfo_reverse(s)` — writes into `s`, which C alone can do |
| C++ | `reverse(std::string_view s)` → `std::string`, by UTF-8 code point |
| C# | `s.Reverse()` → `string`, by `Rune` — the string overload, which C# picks over LINQ's `Enumerable.Reverse` for a `string` receiver |
| Go | `Reverse(s string) string`, by rune |
| JavaScript | `reverse(s)` |
| TypeScript | `reverse(s: string): string` |
| Rust | *(omitted — `s.chars().rev().collect()`)* |
| Java | *(omitted — `new StringBuilder(s).reverse()`, which keeps surrogate pairs whole)* |
| Python | *(omitted — `s[::-1]`)* |
| Ruby | *(omitted — `s.reverse`)* |

| Concern | Decision |
|---|---|
| unit | **code points** everywhere but C: `[...s]` in JS/TS (not `s.split("")`), runes in Go, `Rune`s in C#, UTF-8 sequences in C++, where a byte that opens no valid sequence is one unit; bytes in C |
| combining marks | not preserved as units — a grapheme cluster reverses into its parts; the same caveat every host's own reverse carries |
| empty input | the empty string |
| C's shape | in place, returning `s`, because C's string is a mutable buffer the caller owns; every other port would have to allocate |
| cost | O(n) time, O(n) space (O(1) in C) |

**JavaScript and TypeScript qualify for the surrogate trap.** The reflex
`s.split("").reverse().join("")` splits on UTF-16 code units and tears every
non-BMP character in half — an emoji comes back as two replacement characters.
`[...s]` iterates code points, which is what `reverse` does here. The fold in the
corpus already spells it that way; what morfo adds is that the caller stops having
to know.

**Go, C# and C++ qualify for a unit to get right.** Go's row is three lines through
`[]rune`; C#'s `new string(s.Reverse().ToArray())` reverses UTF-16 code units and tears a
surrogate pair, as JavaScript's `split("")` does; C++'s `std::ranges::reverse` reverses the
bytes of a UTF-8 string, which breaks every character past ASCII.

**C qualifies for the loop and the length.** `for (i = 0, j = strlen(s) - 1; i < j;
…)` is four lines, and `strlen(s) - 1` on an empty string is `SIZE_MAX`.

## `with_char_at`

The string with the character at `index` replaced, as a **new string** — the
operation the six hosts with immutable strings make the caller spell as a slice, a
concatenation, or a round trip through a builder.

| Language | Call |
|---|---|
| Go | `WithCharAt(s string, i int, c rune) string` |
| Java | `Strings.withCharAt(s, i, c)` |
| C# | `WithCharAt(s, i, c)` |
| JavaScript | `withCharAt(s, i, c)` |
| TypeScript | `withCharAt(s: string, i: number, c: string): string` |
| Python | `with_char_at(s, i, c) -> str` |
| C | *(omitted — `s[i] = c`)* |
| C++ | *(omitted — `s[i] = c`)* |
| Rust | *(omitted — `s.replace_range(i..i + 1, …)`)* |
| Ruby | *(omitted — `s[i] = c`)* |

| Concern | Decision |
|---|---|
| index | in the host's own string unit — **runes in Go**, `char` in Java and C#, code points in JS/TS and Python |
| negative index | an error, not counted from the end; `at` in [collections.md](collections.md) is where that convention lives, and a string index that silently wraps is a bug factory |
| out of range | the host's own failure — Java and C# throw, Go and Python raise |
| `c` | exactly one character; a longer replacement is an error |
| the original | never modified — the name says so |
| cost | O(n), one allocation |

**Go's index is a rune index, and that is the whole point.** The fold in the corpus
is `b := []byte(s); b[i] = c; s = string(b)`, which is a byte index: it silently
corrupts any string with a multi-byte character before position `i`, and the comment
under the row says so. `WithCharAt` walks runes, so `i` means what the caller
thinks.

**Java and C# qualify for the builder.** Three lines and a whole second object to
change one `char`. JS, TS and Python qualify for the slice sandwich
`s[:i] + c + s[i+1:]`, which is correct and unreadable, and which every reader
rewrites from scratch each time.

## `split_n`

`s` split on `sep` into **at most `n` pieces**, the last one holding the rest of the string
unsplit. Go's `strings.SplitN` is the precedent and the argument order.

| Language | Call | Result |
|---|---|---|
| C | `morfo_split_n(s, sep, n, parts)` → `size_t` | in place: writes `'\0'` over each separator it splits on and the pieces' starts into a caller's `parts` of `n`, as `strtok` writes into its string; returns the count |
| C++ | `split_n(std::string_view s, std::string_view sep, std::size_t n)` → `std::vector<std::string>` | |
| JavaScript | `splitN(s, sep, n)` | an array |
| TypeScript | `splitN(s: string, sep: string, n: number): string[]` | |
| Go | *(omitted — `strings.SplitN`)* | |
| Rust | *(omitted — `str::splitn`)* | |
| Java | *(omitted — `split(Pattern.quote(sep), n)`)* | |
| C# | *(omitted — `Split(sep, n)`)* | |
| Python | *(omitted — `split(sep, n - 1)`)* | |
| Ruby | *(omitted — `split(sep, n)`)* | |

| Concern | Decision |
|---|---|
| `n` | `n >= 1`; `n == 1` gives the whole string as one piece |
| fewer separators than `n - 1` | as many pieces as there are, never padded |
| empty `sep` | an error in every port |
| empty pieces | kept: `"a,,b"` on `","` gives `a`, the empty string, `b` |
| cost | O(len(s)) |

**JavaScript and TypeScript qualify for a wrong answer.** `s.split(sep, n)` stops after
`n` pieces and **throws the rest away**: `"a,b,c,d".split(",", 2)` is `["a", "b"]`, not
`["a", "b,c,d"]`. The page's workaround splits everything and joins the tail back.
**C and C++** have no split at all.

## `trim`, `trim_start` and `trim_end` — C++ only

The string without the whitespace at both ends, at the start, or at the end, as a copy.

| Language | Call |
|---|---|
| C++ | `trim(std::string_view s)`, `trim_start(…)`, `trim_end(…)` → `std::string` |
| C | *(deferred — a copy is an allocation the caller must free, which none of this port's string functions hand back yet)* |
| the other eight | *(omitted — `strings.TrimSpace`, `trim`, `strip`, `Trim`, `trim`, `strip`, `strip`)* |

| Concern | Decision |
|---|---|
| whitespace | the six ASCII characters `isspace` takes in the `"C"` locale: space, `\t`, `\n`, `\v`, `\f`, `\r`. Unicode spaces are not trimmed — the line most contest input stands on, and the one `std::isspace` draws |
| all whitespace or empty | the empty string |
| cost | O(len(s)) |

**C++ has no trim at all**: the page's spelling is `find_first_not_of` and
`find_last_not_of` over a string of the six characters, with the `npos` of an all-blank
string to remember.

## `replace_all` and `replace_first`

Every occurrence of `old` replaced by `nw`, or only the first, as a new string.

| Language | `replace_all` | `replace_first` |
|---|---|---|
| C++ | `replace_all(s, old, nw)` → `std::string` | `replace_first(s, old, nw)` → `std::string` |
| C# | *(omitted — `Replace`)* | `s.ReplaceFirst(old, nw)` |
| Go, Rust, Java, JavaScript, TypeScript, Python, Ruby | *(omitted — each ships both)* | *(omitted)* |
| C | *(deferred — as `trim`)* | *(deferred)* |

| Concern | Decision |
|---|---|
| matching | literal text, ordinal — never a pattern |
| empty `old` | an error: C# throws `ArgumentException`, as its own `Replace` does; C++ throws `std::invalid_argument` |
| overlapping matches | scanned left to right, resuming after each replacement, as every host's `replace` does |
| cost | O(len(s) · len(old)) worst case |

**C++ has `std::string::replace`, which replaces a range and searches nothing**: replacing
every occurrence is a `find` loop or a `views::split` and `join_with` pipeline. **C#** has
no replace-once without a `Regex`.

## `repeat`

`s` written `n` times, as a new string.

| Language | Call |
|---|---|
| C++ | `repeat(std::string_view s, std::size_t n)` → `std::string` |
| C# | `s.Repeat(n)` |
| the other eight | *(omitted — `strings.Repeat`, `repeat`, `*`, or deferred in C)* |

| Concern | Decision |
|---|---|
| `n == 0` | the empty string |
| negative `n` | C#'s `ArgumentOutOfRangeException`; C++ takes a `std::size_t` |
| cost | O(len(s) · n), one allocation |

**C++ spells it `std::views::repeat(s, n) | std::views::join | std::ranges::to<std::string>()`**
and **C#** `string.Concat(Enumerable.Repeat(s, n))`.
