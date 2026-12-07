# frozen_string_literal: true

require_relative "tokenizer"
require_relative "cast"

module Morfo
  # Reads a full line and splits it on whitespace into an Array, casting
  # each token. The cast can be given as a block, a Symbol (via +&:to_i+),
  # or a conversion Class (+Integer+, +Float+, ...). One of these is
  # always required — there is no default cast.
  #
  #   Morfo.readln { |s| s }         # => ["foo", "bar"]
  #   Morfo.readln { |s| s.to_i }    # => [1, 2, 3]
  #   Morfo.readln(&:to_i)           # => [1, 2, 3]
  #   Morfo.readln(Integer)          # => [1, 2, 3], raises on bad input
  #
  # Integer and Float read decimal numbers only, by the grammar every port
  # shares: "010" is 10, "0x10" and "1_000" raise ArgumentError, "inf" and
  # "nan" are Floats, and a number past Float::MAX raises RangeError.
  #   Morfo.readln { |s| s.to_i }.to_set  # => #<Set: {1, 2, 3}>
  def self.readln(cast = nil, &block)
    cast = token_cast(cast, block, :readln)
    Tokenizer.next_line_tokens.map(&cast)
  end
end
