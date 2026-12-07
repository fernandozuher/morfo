# frozen_string_literal: true

require_relative "tokenizer"

module Morfo
  # Reads and discards a full line, for input that must be consumed from
  # stdin but isn't otherwise needed.
  def self.skip_input_ln
    Tokenizer.next_line_tokens
    nil
  end
end
