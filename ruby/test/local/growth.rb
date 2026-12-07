# frozen_string_literal: true

# Growth measured with the clock, run by hand: ruby -Ilib test/local/growth.rb
# Not in the suite (the glob takes *_test.rb), since a clock fails by chance.
# Each row shows the time at n and 2n; a ratio near 2 is linear, near 4 quadratic.
require "stringio"
require_relative "../../lib/morfo"

def seconds
  started = Process.clock_gettime(Process::CLOCK_MONOTONIC)
  yield
  Process.clock_gettime(Process::CLOCK_MONOTONIC) - started
end

def best_of(rounds, &block) = (1..rounds).map { seconds(&block) }.min

def with_stdin(text)
  saved = $stdin
  $stdin = StringIO.new(text)
  yield
ensure
  $stdin = saved
end

# A row with +limit+ is a claim, and the script exits 1 if a doubling exceeds it.
$claims_broken = 0

def row(name, sizes, limit: nil)
  times = sizes.map { |n| yield n }
  ratios = times.each_cons(2).map { |a, b| b / a }
  worst = limit && ratios.max > limit
  $claims_broken += 1 if worst
  puts format("%-44s %s  ratios %s%s", name, times.map { |t| format("%.4fs", t) }.join(" "),
              ratios.map { format("%.2f", it) }.join(" "), worst ? "  ABOVE #{limit}" : "")
end

SIZES = [50_000, 100_000, 200_000].freeze

row("read n ascii tokens, one line", SIZES) do |n|
  input = "ab " * n
  best_of(3) { with_stdin(input) { Morfo.read(n) { |s| s } } }
end

# Quadratic before the tokenizer's cursor counted bytes: ratios near 4.
row("read n non-ascii tokens, one line", SIZES, limit: 3) do |n|
  input = "é " * n
  best_of(3) { with_stdin(input) { Morfo.read(n) { |s| s } } }
end

row("readln n non-ascii tokens", SIZES) do |n|
  input = "#{"é " * n}\n"
  best_of(3) { with_stdin(input) { Morfo.readln { |s| s } } }
end

row("read n tokens, one per line", SIZES) do |n|
  input = "ab\n" * n
  best_of(3) { with_stdin(input) { Morfo.read(n) { |s| s } } }
end

row("trailing_zeros of 2**bits", [1 << 20, 1 << 21, 1 << 22]) do |bits|
  value = 2**bits
  best_of(5) { 200.times { Morfo.trailing_zeros(value) } }
end

row("nth_element, n fixnums, random", SIZES.map { it * 4 }) do |n|
  rng = Random.new(20_261_121)
  input = Array.new(n) { rng.rand(1 << 40) }
  best_of(3) { Morfo.nth_element(input.dup, n / 2) }
end

row("merge, n + n fixnums", SIZES.map { it * 4 }) do |n|
  a = Array.new(n) { 2 * it }
  b = Array.new(n) { 2 * it + 1 }
  best_of(3) { Morfo.merge(a, b) }
end

exit 1 if $claims_broken.positive?
