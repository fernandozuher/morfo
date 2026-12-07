# Module: `nullish`

Coalescing missing and empty values — JavaScript's `??` and `||`, ported to all ten
languages.

Two operations:

- **`or_if_null`** — null-only coalescing (`??`). Only null triggers the fallback.
  The name carries **each language's own word for null**, so the ports spell it
  `or_if_nullptr` (C, C++), `OrIfNil` (Go), `or_if_nil` (Ruby), `or_if_none`
  (Rust, Python), `orIfNullish` (JavaScript, TypeScript), `orIfNull` (Java) and
  `OrIfNull` (C#).
  `or_if_null` below is the dictionary form; the parity table gives the ten.
- **`or_if_falsy`** — falsy-aware coalescing (`||`). Zero, the empty string and
  empty collections trigger it too. One name in all ten, unlike its sibling above,
  and for a stated reason — see [The two names](#the-two-names).

## Semantics

```
or_if_null(null, 0, 10)      // 0   — zero is a value, not an absence
or_if_null("", "default")    // ""  — so is the empty string
or_if_null(null, "default")  // "default"

or_if_falsy(0, 10)           // 10  — zero is falsy
or_if_falsy("", "default")   // "default"
or_if_falsy([], [1, 2])      // [1, 2]
```

Both are variadic. Each returns the first argument that passes its test. If none
does, `or_if_null` returns null and `or_if_falsy` returns its last argument — not null, because
two falsy values need not be equal, and the caller's own last value is the
meaningful one. With no arguments at all, both return the language's empty answer
rather than throwing.

### The falsy set

`or_if_falsy` treats these as falsy in every port:

| | |
|---|---|
| null | `null`, `nil`, `None`, `undefined`, `nullptr`, `nullopt`, a nil pointer |
| boolean | `false` |
| numeric zero | `0`, `-0`, `0.0`, `0L`, `Decimal(0)`, `BigDecimal("0.00")` — any numeric type's zero |
| NUL character | `'\0'`, where a character is a type of its own and a number: `char` in C++, C#, Java and Rust, a `rune` in Go. A string holding one NUL is not empty, so it is truthy everywhere |
| empty string | `""` |
| empty collection | any list, array, map, set or other container with no elements |

Everything else is truthy — **unless the value's own type says otherwise**, which
only the ports whose language gives it a way to say can honour. Python asks
`__bool__` and then `__len__`, in that order, and Ruby asks `empty?`, so a class of
the caller's own is falsy there when it declares itself empty:

```ruby
Morfo.or_if_falsy(Basket.new(0), "fallback")   # "fallback" — Basket#empty? said so
```

The other eight judge by the table alone. C could not do otherwise even in
principle: `morfo_or_if_falsy` dispatches through `_Generic` over a closed list of built-in
types, and a struct has no way to answer. That asymmetry is deliberate — a port
honours the host's own protocol where the host has one, rather than every port
being held down to what C can express.

Two consequences worth stating:

- A **populated** container is truthy, including a `Map` or `Set` whose contents
  are not own enumerable properties. So is a non-container object such as a `Date`
  or a class instance — in the eight ports that judge by the table. In Python and
  Ruby a class instance answers for itself.
- **`NaN` is truthy, in all ten.** JavaScript's own `||` calls it falsy, and the JS
  and TS ports do not follow it here; the other eight answer this way by
  arithmetic, since `== 0` and `== default` are both false for a NaN.
  It is not the nothing of its type — a float's zero is `0.0` — but the value a
  calculation returns when it failed, and coalescing on it hides the failure
  rather than filling an absence.

### What each port cannot express

- **Go's `OrIfFalsy`** takes `comparable`, which excludes slices and maps, so an empty
  container cannot even be passed: `OrIfFalsy([]int{}, xs)` is *`[]int` does not satisfy
  comparable*, at compile time. It compares against the type's zero value.

  It could be fixed and deliberately is not. Relaxing the constraint to `any` and testing
  through `reflect` — `Len() == 0` for a slice, map, array, string or channel, `IsZero()`
  otherwise — would put Go's falsy set beside the other eight. The price is three things:
  `reflect` enters a port whose entire import list is `bufio`, `cmp`, `fmt`, `iter`,
  `maps`, `math`, `os`, `slices`, `strings` and `unicode`; a comparison in the smallest
  function here becomes a reflection call; and the compile-time rejection goes away, so
  any type at all would be accepted. Two ports would become one, and this document would
  still owe the reader the exception.
- **Go's `OrIfNil`** takes `...*T`. A pointer is the only absence a Go generic can
  test for; over `comparable`, zero and absent are the same bit pattern, so a
  bare variadic `OrIfNil(0, 10)` could not tell them apart and would return 10.
- **C's `morfo_or_if_falsy`** dispatches on the first argument's type, so every argument
  converts to it. There is no empty-collection arm, and there can be none: an array
  **decays to a pointer** at the call, so the length is gone before `_Generic` sees the
  argument and nothing can recover it. `morfo_or_if_falsy(empty, full)` is *`_Generic`
  selector of type `int *` is not compatible with any association*. The ways out are a
  `(pointer, length)` pair — a different signature, and this call has no `(v, n)` form in
  any port — or a struct, which `_Generic` cannot dispatch on generically.
- **C's `morfo_or_if_nullptr`** takes an array of `void *` plus a count, because C has
  neither generics nor a variadic form that preserves types. `morfo_or_if_nullptr_of(...)`
  is the argument-list spelling the other nine have, the way `morfo_max_of` stands beside
  `morfo_max`: a macro gathering its arguments into a `(void *[]){...}` literal and passing
  the count `sizeof` reads off it. It erases the type exactly as the array form does, and
  since any object pointer converts back from `void *` without a cast, the caller does not
  see it.

## Signature parity

### `or_if_null` — null-only

| Language | Signature | Shape |
|---|---|---|
| C++ | `or_if_nullptr(T v, T fallback, ...)` — overloads for pointers, for `optional<T>` with a `T` fallback, for `optional<T>` throughout, and for non-nullable `T` | 2+ args |
| C# | `Coalesce.OrIfNull<T>(params ReadOnlySpan<T?> values) -> T?` | variadic, no array made for the arguments |
| Java | `OrIfNull.orIfNull(T... values) -> T` | variadic |
| Go | `OrIfNil[T any](vs ...*T) *T` | variadic, pointers |
| Rust | `or_if_none<T: Clone>(values: &[Option<T>]) -> Option<T>` | slice |
| C | `void *morfo_or_if_nullptr(void **values, size_t count)`, and `morfo_or_if_nullptr_of(...)` over it | array + count, or 1+ args |
| Python | `or_if_none(*values)` | variadic, mixed types |
| Ruby | `Morfo.or_if_nil(*values)` | variadic, mixed types |
| JavaScript | `orIfNullish(...values)` | variadic, mixed types |
| TypeScript | `orIfNullish<T extends readonly unknown[]>(...values: T): T[number]` | variadic, mixed types |

### `or_if_falsy` — falsy-aware

One name, spelled in the host's own case convention. No aliases.

| Language | Primary | Shape |
|---|---|---|
| C++ | `or_if_falsy<T>` | 2+ args |
| C# | `Coalesce.OrIfFalsy<T>(params ReadOnlySpan<T> values) -> T` | variadic, no array made for the arguments |
| Java | `OrIfFalsy.orIfFalsy(T... values) -> T` | variadic |
| Go | `OrIfFalsy[T comparable](vs ...T) T` | variadic |
| Rust | `or_if_falsy<T: Clone + Default + PartialEq>(values: &[T]) -> T` | slice |
| C | `morfo_or_if_falsy(...)` — `_Generic` over `int`, `long`, `long long`, `double`, `float`, `bool`, `char *`; text comes back `char *` when every argument is and `const char *` when one is not | 2–8 args |
| Python | `or_if_falsy` | variadic, mixed types |
| Ruby | `Morfo.or_if_falsy` | variadic, mixed types |
| JavaScript | `orIfFalsy` | variadic, mixed types |
| TypeScript | `orIfFalsy<T extends readonly unknown[]>(...values: T): T[number]` | variadic, mixed types |

**Rust's two take a slice**, where `counter`, `gcd`, `merge` and the rest of the
crate take an `IntoIterator` by value. The slice stands for the argument list Rust
has no syntax for: a few values written at the call site, `or_if_falsy(&[a, b, c])`,
which stay the caller's afterwards, with one clone, of the answer. An iterator by
value would take `a`, `b` and `c` from the caller to hand one of them back; and for
two `Option`s the language already has `a.or(b)`.

## Design notes

### Mixed-type call sites are available only in the dynamic ports

A call mixing a number with a string fallback — `bonAppetit(data) or "Bon Appetit"`
— works in Python, Ruby, JavaScript and TypeScript. TypeScript manages it because
the rest parameter is typed as a tuple, so each argument keeps its own literal type
and the return is their union; a homogeneous `...values: T[]` would lock `T` to the
first argument and reject the rest.

C++, C#, Java, Go, Rust and C require one type for all arguments. There is no
correct same-type rewrite: stringifying the number first turns `0` into `"0"`, which
is a non-empty string and therefore truthy, changing the answer. Those six use an
ordinary conditional at such a call site.

### The null term is the host's word, the falsy term is not

`or_if_null` is the one name in the library that changes word from port to port, and
it is deliberate: null is the rare concept every one of the ten has and every one of
the ten calls something else — `nullptr`, `nil`, `None`, `null`, and in JavaScript a
pair, `null` and `undefined`, whose own name for the pair is *nullish*. A Go
programmer reading `OrIfNull` would look for a `null` the language does not have.

`or_if_falsy` stays one word everywhere for the opposite reason. There the
falsy set is **morfo's**, not the host's: an empty collection triggers the fallback
in all ten, which is not what Go's zero value, C#'s `default` or JavaScript's `||`
means by falsy. Naming those after the host would claim a rule the host does not
have — see [The falsy set](#the-falsy-set) above.

### Deduction in C++ follows the first argument only

`or_if_falsy(firstName, lastName, "Anonymous")` mixes `std::string` with `char[10]`. If
every parameter took part in deduction, `T` would have to be both and the call
would not compile. Only the first argument deduces; the rest are a pack constrained
to convert to its result type. The result is decayed, so a string literal yields
`const char *` rather than an array type that cannot be returned.

### C's `or_if_falsy` is `_Generic` over a nested binary step

`morfo_or_if_falsy` is a variadic macro over `MORFO_OR_2_`..`_8_`, each a `_Generic` dispatch
on the first argument's type — the same nesting `morfo_max_of` uses, and for the
same reason: C cannot write "N arguments, one falsy test" generically, so the binary
step is duplicated once per type and the macro picks one. The steps are
`static inline` in the header, so `morfo_or_if_falsy` costs a comparison per argument rather
than a call.

There is deliberately no generic pointer arm. A `default:` association would have to
return `void *`, pushing a cast onto every caller — and `morfo_or_if_nullptr` already
exists for exactly that null check.

Unlike `sum`, `max` and `min`, `or_if_falsy` has no `(v, n)` array form in any port: it folds
over a fixed argument list everywhere.

### The two names

Each says what triggers the fallback, which is the only difference between them.
Neither has an alias. `orIfEmpty` would name a condition that is not the one (zero
and `false` are not empty), `orElse` would name the *other* function's condition and
collide with Java's `Optional.orElse`, and a reader who reads an alias learns the
wrong rule. `or` alone would be the shortest, but it needs bending in three ports —
`or_` in C++ (a reserved alternative token), `or_` in Python (a keyword),
`Or.OrFunc` in C# (a member cannot share its enclosing type's name) — where
`or_if_falsy` collides with nothing in any of the ten.
