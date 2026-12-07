# frozen_string_literal: true

require_relative "tokenizer"

module Morfo
  # Reads and discards +n+ whitespace-delimited tokens (default 1), for
  # input that must be consumed from stdin but isn't otherwise needed.
  #
  #   Morfo.skip_input     # discard one token
  #   Morfo.skip_input(3)  # discard 3 tokens
  def self.skip_input(n = 1)
    Tokenizer.skip_tokens(n)
    nil
  end
end
