# frozen_string_literal: true

module Morfo
  # The count of zero bits below the lowest set bit of +n+.
  #
  #   Morfo.trailing_zeros(1)    # returns 0
  #   Morfo.trailing_zeros(12)   # returns 2  — 0b1100
  #   Morfo.trailing_zeros(96)   # returns 5  — 0b1100000
  #
  # Ruby ships no such method, so the fold it replaces is
  # <tt>(n & -n).bit_length - 1</tt>: an idiom a reader has to decode, and
  # silently wrong for zero, where it answers -1.
  #
  # A Ruby Integer has no width, so zero has no answer — there is no 32 or 64
  # to report — and neither has a negative number, whose two's complement runs
  # left without end. Both raise ArgumentError rather than inventing a width.
  # A non-Integer raises TypeError, which is what Integer#& itself raises.
  #
  # +popcount+, the other half of this pair, is deliberately absent: Ruby has
  # accepted Integer#bit_count (Feature #20163), and shipping the operation here
  # would be shipping an operation the language is about to have.
  # See docs/modules/math.md.
  def self.trailing_zeros(n)
    unless n.is_a?(Integer)
      raise TypeError, "Morfo.trailing_zeros: expected an Integer, got #{n.class}"
    end

    unless n.positive?
      raise ArgumentError,
            "Morfo.trailing_zeros: undefined for #{n}; a Ruby Integer has no width"
    end

    (n & -n).bit_length - 1
  end
end
