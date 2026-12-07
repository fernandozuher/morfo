# Module: `io.input`

Stdin reading. Three functions: `read` (one or more values), `readln` (the values on
one line), and `skip_input` (discard a token or line that has to be consumed but is
not otherwise needed).

Reading is **token-based**, not line-based: every port keeps one cursor over stdin
and hands out whitespace-delimited tokens, so `read` and `readln` compose in the
order they are written.

## Error contract

Reading past end of input, or hitting a token that does not parse as the requested
type, is an **error** in every port — raised the way that language raises errors.
No port returns a zero value to signal absence, because a zero is
indistinguishable from a legitimately-read `0`.

| Port | End of input | Unparseable token |
|---|---|---|
| C++ | `std::runtime_error`: `morfo: end of input while reading a token` | `std::runtime_error`, naming the token: `morfo: cannot parse "12x" from input` |
| C# | `EndOfStreamException` | `FormatException`, or `OverflowException` for a number out of range |
| Java | `UncheckedIOException` wrapping `EOFException` | `NumberFormatException`, or `IllegalArgumentException` from `readLnBooleans` |
| Python | `EOFError` | whatever the cast raises, normally `ValueError` |
| Ruby | `EOFError` | whatever the cast raises; `ArgumentError` from the `Integer` and `Float` casts, or `RangeError` for a number out of range |
| JavaScript, TypeScript | `Error` | `Error` |
| Rust | panic | panic, naming the token |
| Go | panic | panic, naming the token |
| C | message on stderr, then `exit(EXIT_FAILURE)` | same |

Java wraps `EOFException` in `UncheckedIOException` because the tokenizer is
reached from call sites that declare no checked exception.

C ends the process because that is the whole error-reporting vocabulary this port
has — it already does the same on allocation failure, and returning a code would
reshape every read signature. Go and Rust panic for the adjacent reason: Go has no
exceptions, and threading an `error` or a `Result` through every read would put a
check at every call site in a library whose point is terse ones.

**JavaScript and TypeScript reach the contract through the parser's result**, since
there the parser is a caller-supplied function and the port cannot ask it whether a
token was well-formed. The common ones — `Number`, `parseInt`, `parseFloat` —
report failure by returning `NaN` rather than throwing, so a `NaN` result is
rejected and the offending token named. `'NaN'` itself is let through as the one
token that asks for it outright, and parsers that throw (`BigInt`) or cannot fail
(`String`) are untouched. Ruby is the port where this does not hold: `&:to_i` turns
`"x"` into `0` and raises nothing, which is why its row above says only "whatever
the cast raises". A rejecting cast is the class in place of the block:
`read(Integer)`, `read(n, Integer)`, `readln(Integer)`.

## The grammar of a numeric token

Where the reader names the type it reads, what a token may be is the same in every
port:

| Read as | A token is |
|---|---|
| a signed integer | an optional `+` or `-`, then decimal digits |
| an unsigned integer | an optional `+`, then decimal digits — no `-`, not even `-0` |
| a floating-point number | an optional sign, digits with an optional point (`1.5`, `5.`, `.5`) and an optional exponent (`e` or `E`, an optional sign, digits) — or `inf`, `infinity` or `nan`, in any case, with an optional sign |

The digits are the ASCII ones and the base is ten whatever the token starts with:
`010` is ten and `08` is eight. Nothing else is a number — not a prefix (`0x10`,
`0b11`, `0o17`), a separator (`1_000`, `1,5`), a point or an exponent in an integer
(`5.0`, `1e3`), a hexadecimal significand (`0x1p3`), a suffix (`1.5f`, `1d`), a
payload (`nan(abc)`), a digit of another script (`٣`), nor a number with anything
after it (`12abc`).

**A number out of range is an error**, for a floating-point type as for an integer:
`1e400` read as a `double`, or `1e39` as a `float`, is refused, and only `inf` and
`infinity` read as infinity. A number *under* the smallest is not out of range: it
reads as the nearest value the type has, a subnormal or a signed zero — `5e-324` is
read, and `1e-400` is `0`.

That is the grammar of these readers:

| Port | Readers | Notes |
|---|---|---|
| C | every arm of `morfo_read`, `morfo_read_many`, `morfo_read_n` and `morfo_readln` but `char *` | |
| C++ | `read` and `readln` of an integer or floating-point type; a character type and `bool` are not numbers here | while the stream is as it was made — decimal, in the classic locale. A caller who set `std::hex` or imbued a locale asked for that, and `>>` reads the token as it always did |
| C# | `Read` and `ReadLn` of any `IBinaryInteger<T>` or `IFloatingPoint<T>` but `char` | a number out of range is `OverflowException`; `decimal` and `BigInteger` have no `inf` or `nan` to read. Any other `T` is its own `IParsable<T>.Parse`, under the invariant culture |
| Go | every reader of an integer or floating-point kind, a named type included | a type that implements `fmt.Scanner` scans itself, and a `bool` is what `fmt` takes (`1`, `t`, `TRUE` among them) |
| Rust | every reader of an integer or floating-point primitive | any other `T` is its own `FromStr` |
| Java | `readLnBytes`, `readLnShorts`, `readLnInts`, `readLnLongs`, `readLnFloats`, `readLnDoubles` | `read(parser)` and `readLn(parser, factory)` are the caller's: see below |
| Ruby | `read` and `readln` given `Integer` or `Float` | a number past `Float::MAX` is `RangeError`. `Rational`, `Complex` and `String` are their `Kernel` conversions, and a block or a Symbol is the caller's: see below |

The fixtures in `tests/shared/io_fixtures.py` run the same tokens through each of
them.

### Where the parser is the caller's

Java's `read(parser)` and `readLn(parser, factory)`, every reader in JavaScript,
TypeScript and Python, and Ruby's `read` and `readln` with a block or a Symbol take
the parser as an argument. There a token is
whatever that parser takes: the port adds nothing to it and refuses nothing (bar the
`NaN` result above). The host's own parsers each differ from the grammar, and from
one another:

| Port | Parser | Where it differs |
|---|---|---|
| Java | `Integer::parseInt`, `Long::parseLong` | reads a digit of any script: `٣` is 3 |
| Java | `Double::parseDouble` | reads `1d`, `1.5f` and `0x1p3`, and passes over any character up to a space around the number; spells its words `Infinity` and `NaN` only, so `inf` and `nan` are refused; `1e400` is infinity |
| JavaScript, TypeScript | `Number` | reads `0x10`, `0b11` and `0o17`; has one type for both, so `5.0` and `1e3` pass where an integer is meant; spells `Infinity` only; `1e400` is `Infinity` |
| JavaScript, TypeScript | `parseInt`, `parseFloat` | read the number a token *starts with* and drop the rest without a word: `12abc` is 12 and `1,5` is 1, and to `parseInt` `1e3` is 1 and `0x10` is 16 |
| JavaScript, TypeScript | `BigInt` | reads `0x10`, `0b11` and `0o17` |
| Python | `int` | reads `1_000`, and a digit of any script |
| Python | `float` | reads `1_000.5`, and a digit of any script; `1e400` is `inf` |
| Ruby | `Integer(s)` | reads `0x10`, `0b11`, `0o17` and `1_000`, and takes a leading zero for octal: `010` is 8 and `08` is refused |
| Ruby | `Integer(s, 10)` | reads `1_000` and `0d10`; otherwise the grammar |
| Ruby | `Float(s)` | reads `1_000.5`, `0x10` and `0x1p3`; refuses `inf` and `nan`; `1e400` is `Infinity` |
| Ruby | `&:to_i`, `&:to_f` | refuse nothing: the number a token starts with, or zero |

For decimal input the parsers to pass are `Integer::parseInt` and
`Double::parseDouble` in Java, `Number` in JavaScript and TypeScript (never
`parseInt`: it cannot fail), and `int` and `float` in Python. In Ruby it is the
class, `Morfo.read(Integer)` and `Morfo.readln(Integer)`, which follows the grammar;
a block of `Integer(s)` does not, since a number written with a leading zero is
another number to it.

## Signature parity — C++, C#, Go, Rust, Python

| Concern | C++ | C# | Go | Rust | Python |
|---|---|---|---|---|---|
| scalar read | `read<T>()`, or `read()` where the declaration names the type | `Read<T>()` | `Read[T]()` | `read::<T>()` | `read(cast)` |
| several scalars, one call | `read<T1, T2, …>()` → `std::tuple` (2–8) | `Read<T1, …, Tn>()` → value tuple (2–8) | `Read2[A, B]()` … `Read8` | `read_many::<(T1, …)>()` (2–8) | *(omitted — `a, b = read(int, 2)` destructures)* |
| read n values | `read(n)`, `read<T>(n)`, `read<C>(n)` | `Read<T>(n)`, `Read<T,TCollection>(n)` | `ReadN[T](n)`, `ReadNSet[T](n)` | `read_n::<C,T>(n)`, `read_iter::<T>(n)` (lazy) | `read(cast, n)` |
| read one line, split | `readln<T>()` (lazy view), `readln<C>()` | `ReadLn<T>()`, `ReadLn<T,TCollection>()` | `ReadLn[T]()`, `ReadLnSet[T]()` | `read_ln::<C,T>()`, `read_ln_iter::<T>()` (lazy) | `readln(cast, container=None)` |
| skip | `skip_input()`, `skip_input(n)`, `skip_input_ln()` | `SkipInput()`, `SkipInput(n)`, `SkipInputLn()` | `SkipInput()`, `SkipInputN(n)`, `SkipInputLn()` | `skip_input()`, `skip_input_n(n)`, `skip_input_ln()` | `skip_input(n=1)`, `skip_input_ln()` |

## Signature parity — Java, C, JavaScript, TypeScript, Ruby

| Concern | Java | C | JavaScript | TypeScript | Ruby |
|---|---|---|---|---|---|
| scalar read | `read(parser)` | `morfo_read(T)` — `_Generic` on the type name | `read(parser)` | `read(parser)` | `Morfo.read(&cast)`, `Morfo.read(cast)` |
| several scalars, one call | *(omitted — see below)* | `morfo_read_many(&a, &b, …)` (2–8) | `read(p1, p2, …)` → array | `read(p1, p2, …)` → typed tuple (2–8) | *(omitted — `a, b = Morfo.read(2, &cast)` destructures)* |
| read n values | `read(n, parser)`, `read(n, parser, factory)` | `morfo_read_n(out, n)`; `morfo_read_n_alloc(T, n)` | `read(n, parser)`, `read(n, parser, container)` | same as JavaScript | `Morfo.read(n, &cast)`, `Morfo.read(n, cast)` |
| read one line, split | `readLn(parser, factory)`, `readLnBooleans/Bytes/Shorts/Chars/Ints/Longs/Floats/Doubles/Strings()` | `morfo_readln(T, out_len)` | `readLn(parser, container)` | `readLn(parser)`, `readLn(parser, container)` | `Morfo.readln(&cast)`, `Morfo.readln(cast)` |
| skip | `skipInput()`, `skipInput(n)`, `skipInputLn()` | `morfo_skip_input()`, `morfo_skip_input_n(n)`, `morfo_skip_input_ln()` | `skipInput(n=1)`, `skipInputLn()` | same as JavaScript | `Morfo.skip_input(n=1)`, `Morfo.skip_input_ln` |

## Design notes

### The multi-scalar read

Contest input constantly opens with a handful of scalars — `x1 v1 x2 v2` — and the
host languages read them in one line: `cin >> x1 >> v1 >> x2 >> v2;`,
`scanf("%d%d%d%d", …)`. A single-value `read` turns that into one call per value,
which was the only place adopting morfo made a call site *longer*.

```cpp
auto [x1, v1, x2, v2] = morfo::read<int, int, int, int>();
```

Each port follows its own way of returning several values: a `std::tuple` in C++, a
value tuple in C#, multiple returns in Go (`Read2`…`Read8`), a tuple trait in Rust
(`read_many`, since Rust cannot overload `read`), extra parser arguments in JS/TS,
and in C a variadic macro over per-pointer `_Generic`. In every case the reads are
sequenced left to right. Arity caps at 8 wherever a cap is needed, following
`reduce_many`; TypeScript's `read` needs none, its tuple being typed from the
parsers themselves.

Python and Ruby omit it: `a, b = read(int, 2)` already destructures the same-type
case, and a mixed-type form would collide with the existing second parameter. Java
omits it for want of a tuple — the form would need `Read2`…`Read8` records plus
accessors, and `var r = Reader.read(…); r.a()` is no shorter than the per-value
reads it would replace.

### `read` never defaults to string

No port reads a token without a type or parser to read it as. A `read()` that names
none is never a synonym for "give me the raw token" — a default would make the
common numeric case the one that has to be spelled out, and would silently return a
string where a number was meant. `read(String)` / `read<std::string>()` /
`morfo_read(char *)` is the explicit spelling.

C++ is the one port where the type may stand on the other side of the `=`:
`int n = morfo::read();`, `std::vector<int> v = morfo::read(n);` and
`std::vector<int> line = morfo::readln();` return a proxy that converts to the
declared type, and `read`'s token is read at that conversion, as that type. The
declaration names the type; nothing is defaulted. `auto p = morfo::read();` names
none and reads nothing, and `p` does not convert while it has a name: the conversion
takes an rvalue, so a proxy kept in a variable cannot read another token each time it
is converted. `readln`'s proxy holds a line already read, and converts as often as it
is asked.

### `skip_input`, and the one-name-or-two split

The name says what is skipped and from where. A bare `skip()` reads as generic —
skip in an iterator? an index? — and `skip_token()`/`skip_line()` still leaves the
reader to infer "input" from context.

The single-token and n-token forms split the same way `read`/`read_n` does:

- **C++, C#, Java** have real overloading — `skip_input()` and `skip_input(n)` share
  a name.
- **Go, Rust, C** have none, so the n-token form needs its own: `SkipInputN`,
  `skip_input_n`, `morfo_skip_input_n`.
- **Python, JavaScript, TypeScript, Ruby** use one function with `n` defaulting to
  1. `skip_input` never takes a parser, so unlike `read` there is no argument-shape
  ambiguity to resolve first.

### `readln` is not spelled the same everywhere

`readln` in C++, C, Python and Ruby; `readLn` in Java, C#, JavaScript and
TypeScript; `read_ln` in Rust and `ReadLn` in Go. Each follows the host's own word
boundary — Java's `BufferedReader.readLine`, Rust's `BufRead::read_line` — rather
than a single spelling imposed across languages. Rule 1 in
[architecture.md](../architecture.md).

### Laziness

C++'s `readln<T>()` with no container returns a lazy `line_view`. Rust exposes
laziness through separate `_iter` functions (`read_iter`, `read_ln_iter`), having no
implicit-conversion proxies to make one name serve both. Python's `readln` without a
container returns a `map` object.

C#, Go, Java, JavaScript, TypeScript and Ruby always materialize: laziness is less
idiomatic there, and arrays and slices are the common currency anyway.

### Blank lines are skipped

Every port's line reader skips leading whitespace before collecting, mirroring
`std::getline(is >> std::ws, line)`. A consequence worth knowing: no port can read a
genuinely blank line — `skip_input_ln` on a blank line consumes the next non-blank
one instead. Line-oriented formats with meaningful empty lines are not what this
module is for.

### C allocates for the caller

`morfo_read_n_alloc(T, n)` and `morfo_readln(T, &len)` return heap memory the caller
frees. The alternative — a caller-owned buffer — needs a VLA or a maximum size at
every call site, and `morfo_readln` cannot use one at all, since the token count is
not known until the line has been read. `morfo_readln(char *, &len)` is a line of
words: an array of strings, each allocated on its own as `morfo_read(char *)` hands
one out, so each is freed and then the array.

Allocation failure and an unrepresentable size both end the process with a message
on stderr rather than returning a code. That is a deliberate simplification for this
library's use, and the one place morfo takes a decision out of the caller's hands.

### Java's eight `readLn<Primitive>` methods

`readLnBooleans`, `readLnBytes`, `readLnShorts`, `readLnChars`, `readLnInts`,
`readLnLongs`, `readLnFloats`, `readLnDoubles` exist as eight distinct zero-argument
methods because generics erase to `Object` and cannot produce a primitive array.
`readLn(parser, factory)` covers every reference type; these eight cover the
primitives it cannot.

`readLnStrings()` is there for symmetry even though `String` is a reference type —
it saves the caller passing `Function.identity()`.

### Substituting the input source

Only C++ and Ruby can be handed a different stream: C++'s functions take an
`std::istream&` defaulting to `std::cin`, and Ruby's tokenizer reads through a
replaceable `$stdin`. The other eight capture a reader over process stdin in a
static or module-level field on first use, so `System.setIn` / `Console.SetIn` and
their equivalents are **not** usable test seams — the swap appears to work, but the
captured reader keeps draining the first fixture. So the input tests run each port
as a real process with text on a pipe (`tests/run_io.py`);
[architecture.md](../architecture.md#testing) says why no injectable reader was added.
