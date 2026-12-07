[Start here](review/start-here.md) · [1 Licence and AI](CONTRIBUTING.md) · [2 Reviewer's guide](review/README.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · [4 Your port](review/README.md#the-ports) · Reference: **Decisions** · [Open questions](open-questions.md)

# Decisions taken

As you read morfo's code, you will meet choices you may want to question. For
example: the project has no `.clang-format`, and the C and C++ code is formatted by
hand. Several choices like this one were questioned in an earlier review, done by AI
and now closed, and the author decided each of them. This document lists those
decisions and the reason for each.

You need not read the whole list. The page of your port cites the decisions that
hold for the whole port, and the opening walkthrough of each module cites the ones
that hold for it. If a choice in the code puzzles you and it is here, you need not
raise it: a decision taken is not reopened in the first review.

Each item gives the decision in bold; then what draws attention in it, and the
reason it stayed so. An item that begins with **Not now** marks a change the author
agrees could be made, and has put off. It is outside the first review too.

This is the text that holds; [decisions.pt-BR.md](decisions.pt-BR.md) is its
translation into Portuguese.

## In more than one port

- **The C and C++ code is formatted by hand.** A reader may miss a `.clang-format`,
  since CI checks the formatting in other ports. There is none on purpose:
  clang-format cannot keep the layout of C's `_Generic` tables, and would change more
  than half of that port's files.
- **The comments above functions stay as long as they are, in C++, C# and Rust.**
  They are long, often longer than the code they sit on, and repeat part of what is
  in `docs/modules/`. Cutting them to a few lines and a link has already been
  suggested. The author preferred to keep a function's contract, and the reason for
  it, beside the code.

## C

- **The C functions take no `unsigned` type, except `morfo_saturating_add` and
  `morfo_saturating_sub`.** C code keeps lengths and hashes in `size_t` and
  `uint64_t`, and a reader may miss `morfo_sum` or `morfo_max` for those types. The
  port works with a closed set of types (`int`, `long`, `long long`, `double` and
  `float`), and the C README states it once: a `size_t` is converted at the call.
- **`morfo_sign` takes a `char`.** Where `char` is unsigned (Linux on ARM), a `char`
  over 127 is positive and its sign is 1; where it is signed (x86, macOS), the same
  byte is negative and its sign is -1. Dropping the `char` arm has already been
  suggested. It stays, and `sign.h` and the README say what the function answers in
  each case.
- **Not every C function takes a `char`.** `morfo_count` and `morfo_partition` do,
  for example, and `morfo_sort` and `morfo_unique` do not, which may look like the
  lack of a rule. The list stays as it is, and the README says which functions take
  text.
- **The C library has no install rules.** There is no `install()` in CMake and no
  support for `find_package`, so it cannot be installed on a system. The intended
  use is to add the folder to one's own project with `add_subdirectory`, and the
  README says so.
- **Not now: one macro style.** Some files repeat the same function body once per
  type, and others use a macro that generates the bodies. The author agrees that one
  style would be better, and has put the change off.
- **Not now: one loop macro in `reduce_many.h`.** The file has seven macros with the
  same loop, differing only in the number of operations. The author agrees that one
  macro would do, and has put the change off.

## C++

- **`int n = morfo::read();` stays.** The call does not say the type it reads: the
  declaration of the variable does. It works because `read()` returns an object in
  between, a proxy, that converts to the type asked for, and it may surprise a
  reader. The author kept the form, and `docs/modules/io-input.md` describes the
  proxy.
- **`lcm` uses `__builtin_mul_overflow`, not `ckd_mul`.** The first is an extension
  of GCC and Clang, and C++26 has `ckd_mul` for the same purpose, so the swap looks
  natural. But libstdc++'s `ckd_mul` is not `constexpr`, and `lcm` is: after the
  swap, `lcm` would stop working at compile time on GCC.
- **`line_view` stays copyable.** For that it holds its stream in a
  `std::shared_ptr`, which costs an allocation; a move-only view would hold the
  stream as a member, with no allocation. The author kept the copy: a copy of the
  view goes on reading from where the original is.
- **The module files have the extension `.ixx`.** It is MSVC's extension, which this
  port does not use; Clang and GCC document `.cppm`. The extension stays, and the
  README says it is a name only: CMake compiles the files the project lists,
  whatever their extension.

## C#

- **Not now: generic math.** `Gcd`, `Lcm`, `BitWidth` and the saturating pair are
  written once per type, so a sequence of `uint` or of `BigInteger` has no `Gcd`.
  With `IBinaryInteger<T>`, one function would serve every integer type. The author
  agrees, and has put the change off.
- **Not now: one shape for the public surface.** Today it has four: an extension
  class per function, a static class with a factory (`Counter.Of`), a static class
  whose methods repeat its name (`Saturating.SaturatingAdd`) and a class per module
  (`Coalesce`, `Reader`, `Writer`). The author agrees that one shape would be better,
  and has put the change off.

## Go

- **The error of the flush in `Println` and `PrintlnSeq` is dropped.** Both functions
  end with `defer w.Flush()` without looking at the error, so a write to a full disk
  fails in silence; the Rust port panics in the same case. The author kept it so, as
  most code does with the error `fmt.Println` returns, and `docs/modules/io-output.md` says what a
  failed write does in each port.
- **`isFloat` asks `one/2 != 0`, not `reflect`.** The function finds out whether the
  type is floating-point by dividing 1 by 2: in an integer type the result is 0, and
  in a floating-point one it is 0.5. It looks like a trick, where `reflect` would
  say the same directly. But the compiler folds the division to a constant for each
  type, and through `reflect` a `Sum` of integers is slower.

## Java

- **There is no `readInt()`, `readLong()`, `readDouble()` or `readString()`.** A
  reader who knows `java.util.Scanner` expects those names. In morfo, reading one
  token is always `read(parser)`, as in `read(Integer::parseInt)`. One consequence
  is that `System.out.println(Reader.read(Integer::parseInt))` does not compile, and
  the README says a read is assigned to a variable before it is printed.
- **There is no `readInts(n)`, `readLongs(n)` or `readDoubles(n)`.** A line can be
  read into an `int[]`, with `readLnInts()`, but `n` tokens are read only into a
  `List<Integer>`, which is why these three functions have already been suggested.
  The author kept `read(n, parser)` as the one way to read a count of tokens.
- **Not now: one class per module.** Today the public surface has three shapes: a
  class per function with a method of the same name (`OrIfFalsy.orIfFalsy`), a class
  per function with `of` (`Counter.of`, `Gcd.ofInts`) and a class per module
  (`Sequences`, `Search`, `Sets`). The author agrees that one final class per module
  would be better, and has put the change off.

## JavaScript and TypeScript

- **File names are in `snake_case`.** `lower_bound.js` exports `lowerBound`, where
  the custom in JavaScript is `kebab-case` or the exported name itself. The files
  follow the operation names of the module docs, which are the same in the ten
  ports.
- **TypeScript's `reduceMany` has an overload per arity.** There are eight, and one
  variadic signature would be shorter. It does not work here: the operations and the
  seeds come interleaved in the arguments, and a variadic signature cannot type
  that.

## Python

- **`readln` takes four containers only: `list`, `tuple`, `set` and `frozenset`.** It
  may look like a needless restriction, since `readln(int, deque)` raises
  `TypeError`. The set stays closed: each container has its own typed overload, and
  a test pins the refusal of the others.
- **The six older functions take parameters by name.** `read(int, n=3)` works, while
  the newer functions take parameters by position only, and those are two styles in
  one package. The six stay as they are, because tests pin the calls by name.

## Ruby

- **`zip_longest` takes `fill` as its third positional argument.** So
  `Morfo.zip_longest(a, b, c)` does not zip three lists, as it does in Python: it
  takes `c` as the fill. A keyword argument, `fill:`, would avoid the mix-up. The
  author kept the position, because every port that has the function takes `fill` as
  its third argument.

## Rust

- **`or_if_none` and `or_if_falsy` take slices.** The other functions of the crate
  take an `IntoIterator` by value, so these two stand apart.
  `docs/modules/nullish.md` gives the reason: the slice stands for the argument
  list, which Rust has no syntax to take in a variable number.
- **`mod_pow`'s exponent has the type of its base.** So a `u8` base cannot be raised
  past 255, while the standard library's `pow` takes a `u32` whatever the base. The
  function takes the base, the exponent and the modulus in one type, and the author
  kept it so.
- **`distinct` calls `contains` and then `insert`.** That hashes each kept value
  twice. The alternative, calling `insert` alone with a copy of the value, would
  cost a copy per repeated value. The comment beside the loop says so.
