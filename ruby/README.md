# morfo — Ruby

Ergonomic competitive-programming input reading, plus the helpers Ruby leaves out.

Part of [morfo](../README.md), a library ported to ten languages with the same
shape in each. The design docs live in [docs/](../docs).

## Install

Not published to RubyGems yet. Until it is, point a Gemfile at a checkout:

```ruby
gem "morfo", path: "/path/to/morfo/ruby"
```

Requires Ruby 4.0 or later.

## 30 seconds

```ruby
require "morfo"

n = Morfo.read(&:to_i)               # one token
arr = Morfo.read(n, &:to_i)          # n tokens, may span lines
line = Morfo.readln(&:to_i)          # every token on one line

total, biggest = Morfo.reduce_many(arr, :+, 0,
                                        ->(a, x) { [a, x].max }, -Float::INFINITY)
```

Reading is token-based: every function draws from one cursor over stdin, so calls
compose in the order you write them.

## API

| Method | Description |
|---|---|
| `Morfo.read(&cast)` | one token, cast |
| `Morfo.read(n, &cast)` | `n` tokens as an `Array` — may span lines |
| `Morfo.readln(&cast)` | one line, split |
| `Morfo.read(cast)`, `Morfo.read(n, cast)`, `Morfo.readln(cast)` | as above, with a class (`Integer`, `Float`) or a Symbol instead of a block |
| `Morfo.skip_input(n = 1)` | discard `n` tokens |
| `Morfo.skip_input_ln` | discard what is left of the line, or the next non-blank line if nothing is |
| `Morfo.reduce_many(values, op, seed, …)` | N folds in one pass, returned as an `Array`; an `op` is a Symbol (`:+`) or anything answering `call` |
| `Morfo.or_if_nil(*values)` | first non-`nil` |
| `Morfo.or_if_falsy(*values)` | first truthy |
| `Morfo.trailing_zeros(n)` | zero bits below the lowest set bit of a positive `Integer` |
| `Morfo.nth_element(values, k)` | the element a sort would put at `k`, placed there in place, in O(n) |
| `Morfo.merge(a, b)` | two ascending arrays merged in O(n + m), ties from `a` first; a new `Array` |
| `Morfo.zip_longest(a, b, fill = nil)` | pairs to the longer length, the shorter side filled with `fill` |

Reading past end of input raises `EOFError`; a token that does not cast raises
whatever the cast raises.

## What this port deliberately omits

Ruby's `Enumerable` already is most of morfo:

| Not here | Use instead |
|---|---|
| `print`/`println` | `puts values.join(sep)`, `puts values` |
| `counter` | `Enumerable#tally` |
| `count`, `count_if` | `Array#count`, `Array#count { }` |
| `sum`, `max`, `min` | `Enumerable#sum`, `#max`, `#min` |
| `gcd`, `lcm` | `a.reduce(:gcd)`, `Integer#gcd` |
| `sort`, `unique` | `Array#sort!`, `Array#uniq!` |
| `at` | `a[-1]`, `a.at(-1)` |
| `popcount` | `Integer#bit_count`, accepted as Feature #20163; until a release has it, `n.to_s(2).count("1")` |
| `distinct` | `Array#uniq` |
| `group_by` | `Enumerable#group_by` |
| `minmax` | `Enumerable#minmax` |
| `binary_search` | `Array#bsearch` |
| `smallest`, `largest` | `Enumerable#min(k)`, `#max(k)` |
| `chunk_by` | `Enumerable#chunk_while` |
| `reverse` | `String#reverse` |

## Notes

- **The tokenizer reads one line at a time**, with `$stdin.gets`, splits it once
  with `String#split` and hands its tokens out of the Array, so an interactive
  run is not held until end of input. `read(n)` grows its result as tokens
  arrive: a count larger than the input ends in `EOFError`, however large.
  Swapping `$stdin` works as a seam: what was buffered is dropped when the
  object behind `$stdin` changes.
- **`read` has no `container` argument.** `Enumerable` already gives every Array
  `#to_set` and `#to_h`, so `Morfo.read(3) { |s| s }.to_set` covers it.
- **`read` and `readln` accept a class or a block.** The classes are `Integer`,
  `Float`, `Rational`, `Complex` and `String`, and each raises on a malformed token.
  With `&:to_i` nothing does, because `"abc".to_i` is `0` — prefer the class form
  when you want the error. In `read`, an argument that is a class or answers
  `to_proc` is the cast, and anything else is the count: `Morfo.read(Integer)`,
  `Morfo.read(3, Integer)`.
- **The `Integer` and `Float` casts read decimal numbers**, by the grammar
  the typed ports share
  ([io-input.md](../docs/modules/io-input.md#the-grammar-of-a-numeric-token)), not
  Ruby's literals: `010` is 10, where `Integer("010")` is 8 and `Integer("08")`
  raises; `0x10`, `0b11`, `1_000` and `0x1p3` raise `ArgumentError`; `inf`,
  `infinity` and `nan` in any case are Floats; and a number past `Float::MAX`
  raises `RangeError`. `Rational`, `Complex` and `String` are their `Kernel`
  conversions. With a block a token is whatever the block takes.
- **`reduce_many` checks its operations before it reads anything**: one that is
  neither a Symbol nor callable raises `TypeError`, on empty input too.
- **`Morfo.or_if_falsy`'s falsy set is morfo's**, not Ruby's. Ruby calls only `nil` and
  `false` falsy; here `0`, `""` and any object answering `empty?` are falsy too.
- **`Morfo::Tokenizer` is public** but is an implementation detail; treat
  `next_token` and `next_line` as private.
- **`Morfo.trailing_zeros` has no answer for zero**, and none for a negative
  number: a Ruby `Integer` has no width, so there is no 32 or 64 to report and
  no left end to a two's complement. Both raise `ArgumentError`, where the
  `(n & -n).bit_length - 1` it replaces answers `-1` for zero and says nothing.

- **`Morfo.nth_element` rearranges the array it is given** and returns the element
  at `k`; both sides of `k` are left in no particular order. Elements are ordered
  by `<=>`, and two it cannot compare -- `NaN` among them -- raise `ArgumentError`,
  as `Array#sort` does. A negative `k` raises `IndexError` rather than counting
  from the end. It is an introselect, a median-of-three quickselect that sorts the
  remaining range if it has narrowed `2 log2 n` times without finishing, so it
  costs O(n) where `sort![k]` costs O(n log n). `Array#sort` compares Integers,
  Floats and Strings with no method call, which a loop in Ruby cannot match on a
  short array: under 16,384 Integers, 4,096 Strings or 1,024 Floats `nth_element`
  sorts, and costs what `sort![k]` costs. Past that it wins, the more the longer
  the array: a million Integers take 46 ms against 78 ms (15 ms with `--yjit`), a
  million Floats 66 ms against 145 ms. Elements with a `<=>` written in Ruby win
  at any length, four times over at a thousand.

- **`Morfo.merge` is stable and orders by `<=>`**: of two equal elements the one from
  `a` comes first, and two it cannot compare -- `NaN` among them -- raise
  `ArgumentError`, as `Array#sort` does. It replaces `(a + b).sort`, which sorts again
  what was already sorted and is not stable. Without `--yjit`, `(a + b).sort` is still
  the faster of the two on short arrays of Integers, 1.4 times at a thousand a side;
  the two are level at ten thousand, and at a million `merge` takes 59 ms against
  89 ms. On Floats, Strings and elements with a `<=>` of their own `merge` is faster
  at every length, and with `--yjit` on Integers too.
- **`Morfo.zip_longest` is not `Array#zip`**, which stops at its receiver's length and
  pads only with `nil`. Its `fill` is the one object put in every gap.
- **`merge` and `zip_longest` refuse `nil`** with `TypeError`, though `nil.to_a` is
  `[]`: a missing array is not an empty one.

## Development

```bash
gem build morfo.gemspec
ruby -Ilib examples/basic.rb < input.txt
ruby -Ilib test/merge_test.rb             # one test file
# the whole suite, as CI runs it
ruby -Ilib -Itest -e 'Dir.glob("test/**/*_test.rb").sort.each { |f| require File.expand_path(f) }'
```
