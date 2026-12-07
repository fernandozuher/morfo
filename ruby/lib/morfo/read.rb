# frozen_string_literal: true

require_relative "tokenizer"
require_relative "cast"

module Morfo
  # Reads a single whitespace-delimited token and casts it. Or, given a count
  # +n+, reads +n+ tokens into an Array, each cast.
  #
  #   Morfo.read { |s| s }           # => "hello" (raw token)
  #   Morfo.read { |s| s.to_i }      # => 42
  #   Morfo.read(5) { |s| s.to_i }   # => [1, 2, 3, 4, 5]
  #   Morfo.read(Integer)            # => 42, raises on bad input
  #   Morfo.read(5, Integer)         # => [1, 2, 3, 4, 5]
  #
  # The cast is what +readln+ takes: a block, a Symbol, or a conversion Class,
  # where Integer and Float read decimal numbers by the grammar every port
  # shares. One is always required — there is no default cast. An argument
  # that is a Class or answers +to_proc+ is the cast; anything else is the
  # count.
  #
  # There is no "container" argument — chain Enumerable's own conversions
  # on the result: Morfo.read(3) { |s| s }.to_set
  def self.read(n = nil, cast = nil, &block)
    # The commonest call first: one token, cast by the block.
    return block.call(Tokenizer.next_token) if block && n.nil? && cast.nil?

    if cast.nil? && (n.is_a?(Class) || n.respond_to?(:to_proc))
      cast = n
      n = nil
    end
    cast = token_cast(cast, block, :read)

    if n.nil?
      cast.call(Tokenizer.next_token)
    else
      Tokenizer.next_tokens(n, cast)
    end
  end
end
