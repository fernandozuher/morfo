# frozen_string_literal: true

module Morfo
  # Pairs +a+ and +b+ element by element until the longer one ends, filling the
  # shorter side with +fill+.
  #
  #   Morfo.zip_longest([1, 2, 3], [4, 5], 0)   # returns [[1, 4], [2, 5], [3, 0]]
  #   Morfo.zip_longest([1], [4, 5])            # returns [[1, 4], [nil, 5]]
  #
  # Array#zip stops at its receiver's length and pads only with +nil+, so
  # <tt>a.zip(b)</tt> drops the tail of a longer +b+. Ruby's fold is an index
  # up to the longer length, reading past the end of the shorter Array on
  # purpose; Python ships the operation as itertools.zip_longest.
  #
  # +fill+ defaults to +nil+, what reading past the end of an Array gives. It
  # is the one object put in every gap, not a copy per gap, as Python's
  # +fillvalue+ is. Two empty inputs give an empty Array, and neither input is
  # modified. Anything answering +to_a+ is accepted, but not +nil+: a missing
  # Array is not an empty one, and raises TypeError.
  #
  # O(max(n, m)), one new Array of pairs. See docs/modules/collections.md.
  def self.zip_longest(a, b, fill = nil)
    raise TypeError, "Morfo.zip_longest: nil is not a sequence" if a.nil? || b.nil?

    a = a.to_a
    b = b.to_a
    Array.new([a.size, b.size].max) do |i|
      [i < a.size ? a[i] : fill, i < b.size ? b[i] : fill]
    end
  end
end
