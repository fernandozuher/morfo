# morfo — C#

Ergonomic competitive-programming input reading, plus the collections, math and
nullish helpers the BCL leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to NuGet yet. Until it is, reference the projects directly:

```xml
<ProjectReference Include="/path/to/morfo/csharp/Morfo.IO/Morfo.IO.csproj" />
```

There are seven projects, one to a module, and each is referenced on its own:
`Morfo.IO` alone gives `Reader` and `Writer`, and the [Packages](#packages) table
says which holds what. `dotnet pack` makes a `.nupkg` of each, which today exist
only as that local output.

Targets .NET 10.

## 30 seconds

```csharp
using Morfo.IO;
using Morfo.Collections;
using Morfo.Math;

int n = Reader.Read<int>();                            // one token
int[] arr = Reader.Read<int, int[]>(n);                // n tokens, may span lines
var line = Reader.ReadLn<int, List<int>>();            // every token on one line

var freq = Counter.Of(line);                           // Dictionary<int, int>
Writer.Println(new[] { arr.Gcd(), freq.Count });
```

`using static Morfo.IO.Reader;` drops the `Reader.` prefix, which reads closer to
the C++, Rust and TypeScript ports.

Reading is token-based: every method draws from one cursor over `Console.In`, so
calls compose in the order you write them.

## Packages

| Project | Holds |
|---|---|
| `Morfo.IO` | `Reader`, `Writer` |
| `Morfo.Collections` | `Counter`, `AggregateMany`, `IsSorted`, `Transform`, `Windows`, `Sample`, `Merge`, `ChunkBy`, `ZipLongest` |
| `Morfo.Math` | `Gcd`, `Lcm`, `Saturating`, `MinMax`, `BitWidth` |
| `Morfo.Nullish` | `Coalesce` |
| `Morfo.Search` | `LowerBound`, `UpperBound` |
| `Morfo.Combinatorics` | `Combinations`, `Permutations`, `NextPermutation`, `PrevPermutation` |
| `Morfo.Strings` | `WithCharAt`, `ReplaceFirst`, `Repeat`, `Reverse` |

## API

### `Morfo.IO.Reader`

| Method | Description |
|---|---|
| `Read<T>()` | one token |
| `Read<T1, T2>()` … `Read<T1, …, T8>()` | one token per type argument, as a value tuple |
| `Read<T>(n)` | `n` tokens as `T[]` — may span lines |
| `Read<T, TCollection>(n)` | as above, into a collection with a parameterless constructor |
| `ReadLn<T>()` | one line, split, as `T[]` |
| `ReadLn<T, TCollection>()` | as above, into a collection with a parameterless constructor |
| `SkipInput()`, `SkipInput(n)`, `SkipInputLn()` | discard |

`T : IParsable<T>` throughout. Reading past end of input throws
`EndOfStreamException`; a token that does not parse throws `FormatException`, and a
number out of range for its type `OverflowException`.

A numeric token follows the one grammar the ports share
([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)), which is narrower than
`T.Parse`: a sign and decimal digits for an integer, with no `-` for an unsigned
type; digits with an optional point and exponent, or `inf`, `infinity` or `nan` in
any case, for a floating-point type. So `1,5` is refused under every culture (to
`double.Parse` the comma is a group separator, and the token was 15), `-0` is not
an unsigned zero, `5-` is not a `decimal`, and `1e400` is out of range for a
`double` rather than infinity.

### `Morfo.IO.Writer`

`Print<T>(IEnumerable<T>, sep = " ")` and `Println<T>(IEnumerable<T>)`. A number is
written with the invariant culture, whatever the machine's: the text `Reader` reads
back. A `double`, a `float` or a `Half` is the shortest text that reads back, with no
exponent (`0.1`, `1000000000000000`, where `ToString` writes `1E+15`).

### `Morfo.Collections`

| Method | Description |
|---|---|
| `Counter.Of<T>(IEnumerable<T>)` | frequency `Dictionary<T, int>` |
| `values.AggregateMany(op, seed, …)` | N folds in one pass, as a value tuple (2–8) |
| `values.IsSorted()` | whether it is already in ascending order |
| `values.IsSorted(cmp)` | whether it is in the order a sort with the `Comparison<T>` `cmp` would give |
| `values.Transform(f)` | `f` over every element, in place, returning the same list |
| `values.Windows(size)` | every consecutive run of `size`, sliding by one, lazily |
| `values.Sample(k)` | `k` elements without replacement, without reordering the input |
| `a.Merge(b)` | two ascending sequences merged into one, lazily, in O(n + m); ties take `a`'s first |
| `values.ChunkBy(same)` | the runs of neighbours `same(previous, current)` keeps together, lazily, each a fresh `T[]` |
| `a.ZipLongest(b, fill)` | `(First, Second)` pairs until the longer ends, the shorter filled with `fill`, lazily |

`Chunk` is not ported: LINQ already has it. `Windows` is the overlapping cut it has
no answer to, and `ChunkBy` the cut by neighbours. `Merge` exists because
`a.Concat(b).Order()` sorts again from scratch; `smallest`, `largest` and `choice` are
not ported, `Order().Take(k)`, `OrderDescending().Take(k)` and
`arr[Random.Shared.Next(arr.Length)]` already answering them.

### `Morfo.Math`

`values.Gcd()` and `values.Lcm()`, as extension methods over `IEnumerable<int>` and
`IEnumerable<long>`.

`values.MinMax()` — the smallest and the largest together as `(T Min, T Max)`, in one
pass, over any `IEnumerable<T>` with `T : IComparable<T>`; `var (lo, hi) = arr.MinMax();`.
Of equal elements the first is kept for each, and an empty sequence throws
`InvalidOperationException`, as LINQ's `Min` does. `Min()` and `Max()` are two passes,
which a sequence that can be enumerated once does not survive.

`n.BitWidth()` — the bits needed to write `n`, 0 for 0, on `int`, `uint`, `long` and
`ulong`; a negative number has the type's width, 32 or 64. The BCL spelling,
`32 - BitOperations.LeadingZeroCount(n)`, writes the width into the call site.

`mod_pow` and `nth_element` are not ported: `BigInteger.ModPow` and
`Order().ElementAt(k)`, which LINQ runs as a quickselect, already answer them.

`Saturating.SaturatingAdd(a, b)` and `Saturating.SaturatingSub(a, b)`, for `int` and
`long`, clamping at the type's bounds instead of wrapping. Static rather than
extensions, like `System.Math`'s own scalar arithmetic;
`using static Morfo.Math.Saturating;` drops the prefix.

### `Morfo.Search`

| Method | Description |
|---|---|
| `values.LowerBound(x)` | the first index not before `x`, in `[0, Count]` |
| `values.UpperBound(x)` | the first index after `x` |

Over `IList<T>` and `ReadOnlySpan<T>`, `T : IComparable<T>`; the sequence must
already be sorted ascending. `[LowerBound(x), UpperBound(x))` is the run of elements
equal to `x`.

### `Morfo.Combinatorics`

| Method | Description |
|---|---|
| `values.Combinations(r)` | every unordered selection of `r`, as `IEnumerable<T[]>` |
| `values.Permutations(r)` | every ordered selection of `r`, as `IEnumerable<T[]>` |
| `values.NextPermutation()` | the next arrangement, in place; `bool` |
| `values.PrevPermutation()` | the previous one, in place; `bool` |

The two generators enumerate **positions**, as `itertools` does, so duplicates
repeat; each item is a fresh array. The two in-place steps wrap around and answer
`false` at the end, so a `do … while (arr.NextPermutation())` terminates.

### `Morfo.Strings`

| Method | Description |
|---|---|
| `s.WithCharAt(index, c)` | a new string with one `char` replaced, in one allocation |
| `s.ReplaceFirst(old, nw)` | only the first occurrence replaced, ordinal; an empty `old` throws `ArgumentException`, as `Replace` does |
| `s.Repeat(n)` | `s` written `n` times, in one allocation |
| `s.Reverse()` | backwards by `Rune`, so a surrogate pair stays whole |

`s.Reverse()` on a `string` binds to the string overload even with `System.Linq`
imported: an exact receiver beats LINQ's conversion to `IEnumerable<char>`, and the
result is a `string`, not an `IEnumerable<char>`. `Replace` is `replace_all` and is
not ported.

### `Morfo.Nullish`

| Method | Description |
|---|---|
| `Coalesce.OrIfNull<T>(params ReadOnlySpan<T?>)` | first non-null |
| `Coalesce.OrIfFalsy<T>(params ReadOnlySpan<T>)` | first truthy |

## Notes

- **Both calls live on `Coalesce`.** C# has no free functions, so every method lives
  on a type, and a member cannot share its enclosing type's name — which is why a
  class called `Or` had to spell its method `OrFunc`. Naming the class for the module
  instead of for the operation removes the collision: `Coalesce.OrIfNull` and
  `Coalesce.OrIfFalsy`.
- **`Counter.Of` stays even though .NET 9 added `CountBy`**, which returns
  `IEnumerable<KeyValuePair<K, int>>` — a lazy sequence, not a lookup, so reaching a
  count still costs a `ToDictionary`.
- **`AggregateMany` is an extension method** and `Counter.Of` is not: a fold over a
  sequence takes the host's chainable form, while a constructor-like operation does
  not. `Saturating` follows the same line the other way — scalar arithmetic is
  static in the BCL, so it is static here.
- **`LowerBound` and `UpperBound` are not `BinarySearch`.**
  `List<T>.BinarySearch` returns *some* index of an equal element and `~insertionPoint`
  when there is none, so counting a run or inserting before the equals still needs
  the `if (i < 0) i = ~i` correction and still lands mid-run.
- **`Sample` does not shuffle.** The BCL idiom is `Random.Shared.Shuffle(arr)` and a
  slice, which reorders the caller's data; this leaves it alone and costs O(k).
  Randomness is `Random.Shared`'s — not for anything that must be unpredictable.
- **`Morfo.Math` hides `System.Math` only inside a `Morfo.*` namespace.** A file
  with `using Morfo.Math;` still writes `Math.Max(a, b)`: the directive brings in the
  namespace's types, not its name. Code declared in a namespace of its own that
  starts with `Morfo.` (`namespace Morfo.Client`) finds the namespace `Morfo.Math`
  first, and writes `System.Math.Max` there.
- **The tokenizer reads one line at a time**, with `Console.In.ReadLine()`, and
  hands tokens out of it; `int`, `long` and `double` are parsed where they lie,
  with no string made for the token. So what is left of a line after a token is
  the tokenizer's: a `Console.ReadLine()` of your own gets the line after it. On a
  pipe a token is handed out once its line is complete, as at a terminal.
- **`Println` writes by the block.** `Console.Out` flushes at every write, a system
  call a line, so the lines pile up in a 64 KiB block that is handed to `Console.Out`
  when it is full and before the call returns or throws: nothing stays pending past
  the call, a lazy sequence is never held whole, and a `Console.SetOut` of your own
  still gets the lines. What a lazy sequence prints itself while it is enumerated
  comes out before the block its elements wait in. A million `int`s take 74 ms where
  a `Console.WriteLine` each took 863 ms and a 64 KiB `StreamWriter` of your own
  takes 67 ms. `Print` joins first and writes once.
- **`Console.SetIn` is not a usable test seam.** The tokenizer captures `Console.In`
  in a static field on first use, so a later swap is ignored and the reader keeps
  draining the first fixture. See
  [architecture.md](../docs/architecture.md#testing).

## Development

What CI runs, from this directory:

```bash
dotnet build Morfo.sln --nologo -warnaserror
dotnet run --project Morfo.Tests              # the suite
python3 ../tests/run_io.py csharp             # the shared I/O fixtures
dotnet pack Morfo.sln --nologo -o /tmp/nupkg  # the seven packages
dotnet run --project MorfoClient < input.txt
```
