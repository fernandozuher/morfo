# Module: `io.output`

Stdout writing, the counterpart to [io-input.md](io-input.md). Two functions:
`print` puts a whole collection on one line joined by a separator, `println` puts
one element per line.

Implemented in C++, C#, Java, Go, Rust, C, JavaScript and TypeScript. Omitted in
Python and Ruby, where the stdlib already spells this exact shape in one line —
`print(*values, sep=sep)` and `puts values.join(sep)` / `puts values`.

## Signature parity

| Language | `print` (one line, separator) | `println` (one element per line) | Where it lives |
|---|---|---|---|
| C++ | `print(range, sep = " ", os = cout)` | `println(range, os = cout)` | module `morfo.io.output.file` |
| C# | `Writer.Print<T>(IEnumerable<T>, sep = " ")` | `Writer.Println<T>(IEnumerable<T>)` | `Morfo.IO` |
| Java | `Writer.print(Collection<T>, sep)`, plus `int[]`/`long[]`/`float[]`/`double[]` overloads | `Writer.println(Iterable<T>)`, same overload set | package `morfo.io` |
| Go | `Print[T](vs)`, `PrintSep[T](vs, sep)` | `Println[T](vs []T)`, `PrintlnSeq[T](vs iter.Seq[T])` | package `morfoio` |
| Rust | `print(values)`, `print_sep(values, sep)` | `println<I: IntoIterator>(values)` | crate root |
| C | `morfo_print(v, n)`, `morfo_print_sep(v, n, sep)` | `morfo_println(v, n)` | `morfo/print.h` |
| JavaScript | `print(values, sep = ' ')` | `println(values)` | `src/print.js`, `src/println.js` |
| TypeScript | `print(values: T[], sep = ' ')` | `println(values: Iterable<T>)` | `src/print.ts`, `src/println.ts` |
| Python | *(omitted — `print(*values, sep=sep)`)* | *(omitted — `print(*values, sep='\n')`)* | — |
| Ruby | *(omitted — `puts values.join(sep)`)* | *(omitted — `puts values`)* | — |

## Design notes

### Two names, not one `print(values, sep)`

`println(values)` is exactly `print(values, "\n")`. It gets its own name anyway,
because one-element-per-line is the output shape callers need constantly, and
naming it beats asking every call site to spell out `sep = "\n"`. This mirrors
`skip_input` / `skip_input_ln` in [io-input.md](io-input.md).

`println` takes no separator parameter — overriding the separator *is* `print`'s
job, and `println(values, sep)` would just be a second spelling of it.

### `println` accepts a lazy sequence where the host can express one

`println` only iterates, so it has no reason to demand a materialized
collection. C++ takes any `input_range`, C# any `IEnumerable<T>`, TypeScript any
`Iterable<T>`, and JavaScript's `for..of` body accepts the same. A lazy pipeline
— `player.values().map(...)` in JS/TS, `views::transform` in C++ — therefore
prints without being collected into an array first, which is what the rest of
the collections API (`sum`, `max`, `counter`, `countIf`) already allows.

Java takes `Iterable<T>` rather than `print`'s `Collection<T>`, and Rust is
generic over `IntoIterator` rather than `&[T]`. Both are the wider bound:
every collection and slice that `print` takes, `println` takes too.

Go is the one port that needs a second name. `Println` keeps `[]T` and
`PrintlnSeq` takes `iter.Seq[T]`, because Go cannot infer `T` from a constraint
unioning the two — `Sequence[T any] interface { ~[]T | ~func(func(T) bool) }`
compiles, but every call site then has to spell `Println[[]int, int](...)`,
which costs more than the extra name does. This is the exception the
"two names, not one" section above argues against, and it is a language
limitation rather than a design preference.

C cannot join them at all: `morfo_println(v, n)` needs the pointer and the
length.

`print` stays narrower than `println` wherever it joins: JavaScript and
TypeScript call `Array.prototype.join`, Java needs `Collection.stream()`, and
Rust and Go size a buffer from the input's length.

### `println` buffers within the call

A `println` per element is one `write(2)` syscall per line in four of the eight
ports: Go's `os.Stdout` is unbuffered, Rust's stdout is a `LineWriter` that flushes
at every newline, Java's `System.out` auto-flushes, and Node's `console.log` writes
once per call. C and C++ already batch through stdio. Measured over 20 000 lines to
a pipe:

| | C | C++ | Go | Java | Rust | JS |
|---|---|---|---|---|---|---|
| before | 27 | 27 | 20 000 | 20 010 | 20 000 | 20 004 |
| after | 27 | 27 | 20 | 25 | 2 | 6 |

Go at 200 000 lines goes from 0.161 s to 0.020 s.

C# is the fifth: `Console.Out` flushes at every write, so a `Console.WriteLine` per
element was a write per line too. `Writer.Println` hands `Console.Out` one block of
64 KiB at a time, 9 writes for 100 000 lines, and a million `int`s go from 0.86 s to
0.07 s.

The buffer is created inside each call and flushed before it returns, rather than
living at package level. A library gets no exit hook in Go or Rust to flush a
long-lived buffer from, and a buffer that outlives the call could land out of order
with the caller's own printing. Within the call there is nothing to reorder and
nothing left pending. Java buffers *through* `System.out` rather than around it, so
interleaving with a caller's own `System.out.println` is preserved for the same
reason, and C# through `Console.Out`, which a caller may have pointed elsewhere with
`Console.SetOut`. What a lazy sequence prints itself while `println` enumerates it is
not held back with the elements: it comes out before the block they wait in.

A write that fails is not reported the same way in the two ports with no exit hook.
Rust panics, as `std::println!` does. Go's `Println` and `PrintlnSeq` drop the error
of the flush, as `fmt.Println` drops its own: when the reader of a pipe has gone the
process ends by `SIGPIPE` at that write (status 141 from `head -1`), and a full disk
is the one failure that passes in silence.

This costs O(1) extra memory, not O(total output): the buffer is flushed on reaching
64 KB, so a lazy sequence still prints without being materialized — the property the
section above exists to protect.

JavaScript and TypeScript format with `util.format(value)`, which is what
`console.log(value)` itself uses for a single argument, so an object still prints
inspected (`{ a: 1 }`) rather than as `[object Object]`.

`print` needs none of this: it already joins into one string and writes once.

### A floating-point element reads back

A `float` or `double` element is written as the shortest decimal text that reads
back as the same value, with no exponent: `1234567`, `0.1`, `0.30000000000000004`,
`0.0000001`. A judge compares text, and a text that names another number is a
wrong answer.

Rust's `{}` writes this already. C and C++ have to be made to: left to itself,
`os << x` writes six significant digits, `1.23457e+06` for `1234567.0`, and so does
`%g`.

In C++, `print` and `println` write a floating-point element through `std::to_chars`
in fixed notation. A caller who has set the stream's own float format, precision or
locale — `os << std::fixed << std::setprecision(2)` — asked for that and is obeyed,
and a width still applies. Past 2⁵³, where every `double` is an integer, `to_chars`
writes the value's own digits (`99999999999999991611392` for `1e23`) where Rust pads
with zeros; both read back.

A `long double` is written by the same rule. libc++'s `to_chars` converts one to
`double` first, which loses nothing where the two are one type (macOS on ARM) and
loses the value where `long double` is wider (Linux). There `print` takes the fewest
`%Le` digits that `strtold` reads back, as C does below, and lays them out with no
exponent.

C has no `to_chars`: `morfo_print` and `morfo_println` take the fewest `%e` digits
that `strtod` reads back and write the value again with `%f`. The text is the one C++
writes, with one known exception: at a power of two a shorter text may lie on the far
side of the nearest one, and 2⁻⁹⁶ as a `float` gets nine digits where eight would do.
There is no stream state to obey in C; for a fixed number of places the caller has
`printf`.

Go, Java, C#, JavaScript and TypeScript each have a host text that is the shortest
one but turns to an exponent at a threshold of its own: `1e+06` in Go's `fmt`, `1.0E7`
in Java, `1E+15` in C#, `1e+21` in JavaScript. Go asks `strconv.FormatFloat` for the
`'f'` form instead. The other four keep the digits of `Double.toString`,
`double.ToString` and `String(x)` and move the point, zeros filling the gap. Past 2⁵³
all five pad with zeros as Rust does: `100000000000000000000000` for `1e23`.

In every port a whole number has no `.0` (`2`, where `Double.toString` writes `2.0`)
and negative zero is `-0`, which `Array.prototype.join` wrote as `0`. NaN and the
infinities keep the host's names: `NaN` and `Infinity` in Java, C#, JavaScript and
TypeScript, `NaN` and `+Inf` in Go, `nan` and `inf` in C and C++.

Two hosts needed a correction of their own. `Double.toString` never writes fewer than
two digits, so `Double.MIN_VALUE` came as `4.9E-324` where `5E-324` reads back: Java
tries one digit before it keeps the two. And .NET 10's shortest text does not read
back at two powers of two — 2⁻²⁵ is written as `2.980232238769531E-08`, the `double`
below it — so C# reads a power of two back and takes `G17` when it differs.

The rule reaches an element by its type. Go follows it for any element whose kind is
`float32` or `float64`, unless the type has a `String` or `Format` method of its own.
Java follows it for the `float[]` and `double[]` overloads and for a boxed `Float` or
`Double` in a `Collection`. C# follows it for `double`, `float` and `Half`. JavaScript
and TypeScript follow it for every element whose `typeof` is `number`; a number inside
a nested array is still what `join` or `util.format` makes of that array.

### A boolean element is the host's

A `bool` loses nothing whichever way it is written, so each port leaves it to its
host: `true` and `false` in Java, Go, Rust, JavaScript and TypeScript, `True` and
`False` in C#. C has no `bool` arm.

In C++ it is what the stream writes, `1` and `0` as a stream is made. That is the text
`read<bool>` takes back, and the flags of a judge's input are `1` and `0` far more
often than words. A caller who set `std::boolalpha` on the stream asked for `true` and
`false` and gets them, from `print` and from `read` alike.

### In C# the text does not depend on the machine's culture

`Console.WriteLine` formats by the current culture: under pt-BR a `double` came out as
`1,5`, and under sv-SE an `int` took the U+2212 minus sign, neither of which `Reader`
reads back. `Writer` writes every `IFormattable` element with the invariant culture,
the one `Reader` parses with, so a program prints the same bytes on every machine. A
caller who wants the machine's format formats the element first and prints the
strings.

### The name collides with each host's own `println`, deliberately

C++23 has `std::print`/`std::println`; Java, Go and C++ all have some
`println`-shaped operation over a *single* value plus a newline. morfo's means
something adjacent but different: one element **per line**, across a collection.

This diverges from rule 1 in [architecture.md](../architecture.md) (name follows
host precedent). The shared name is worth more for cross-port recognition than the
collision costs, and callers reach these through `morfo::` in every port, so no call
site is ambiguous — the name is reused, not the overload.

### Java's primitive-array overloads are a narrower set than `readLn`'s

`print`/`println` take `Collection<T>` generically, plus `int[]`, `long[]`,
`float[]` and `double[]` — generics erase to `Object` and cannot accept a primitive
array, the same constraint behind `readLnInts` and friends.

There is no `boolean[]`/`byte[]`/`short[]`/`char[]` overload, because the reason
`readLn` needs all eight does not apply here. *Parsing* a token into each primitive
is a distinct operation per type; *formatting* one is not — `String.valueOf` covers
every primitive. A caller holding one of the other four boxes it into a `Collection`
first.

### C dispatches on the array pointer, like `morfo_read_n`

`morfo_print_sep(v, n, sep)` uses `_Generic` on the pointer type of the caller-owned
array, not on a type name, since there is no allocation whose size needs deciding.
The numeric set matches `morfo_read_n`'s (`int`, `long`, `long long`, `double`,
`float`), plus `char *const *` for an array of C strings, which `read_n` has no
equivalent of, and `const char *const *` for one of strings that are not to be
written, which is what `const char *words[] = {"a", "b"}` is. The two have a function
each because C converts a `char **` to a `char *const *` and to nothing with a
`const` further in.

`morfo_print(v, n)` forwards to `morfo_print_sep(v, n, " ")`. Unlike `morfo_at`,
printing genuinely needs the element type to pick a `printf` conversion specifier,
so there is no dodging the dispatch here.
