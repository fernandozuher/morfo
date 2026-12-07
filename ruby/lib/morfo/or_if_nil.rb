# frozen_string_literal: true

module Morfo
  # Returns the first non-nil argument.
  #
  # Pure null-coalescing: zero, empty strings, and false are all valid values.
  # A zero or empty string won't trigger the fallback.
  #
  #   Morfo.or_if_nil(nil, 0, 10)       # returns 0
  #   Morfo.or_if_nil(nil, "", "hi")    # returns ""
  #   Morfo.or_if_nil(nil, nil, 42)     # returns 42
  def self.or_if_nil(*values)
    values.find { !it.nil? }
  end
end
