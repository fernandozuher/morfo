# frozen_string_literal: true

require "minitest/autorun"
require_relative "../lib/morfo"

class TrailingZerosTest < Minitest::Test
  def test_counts_the_zero_bits_below_the_lowest_set_bit
    assert_equal 0, Morfo.trailing_zeros(1)
    assert_equal 1, Morfo.trailing_zeros(2)
    assert_equal 0, Morfo.trailing_zeros(3)
    assert_equal 2, Morfo.trailing_zeros(4)
    assert_equal 2, Morfo.trailing_zeros(12)
    assert_equal 5, Morfo.trailing_zeros(96)
  end

  def test_agrees_with_the_idiom_it_replaces
    (1..1024).each do |n|
      assert_equal (n & -n).bit_length - 1, Morfo.trailing_zeros(n), "n = #{n}"
    end
  end

  def test_a_power_of_two_answers_its_own_exponent
    (0..200).each do |k|
      assert_equal k, Morfo.trailing_zeros(2**k), "2**#{k}"
    end
  end

  # No width to report, so no answer: the idiom's own -1 is what this replaces.
  def test_zero_is_an_error
    error = assert_raises(ArgumentError) { Morfo.trailing_zeros(0) }
    assert_includes error.message, "Morfo.trailing_zeros"
  end

  def test_a_negative_number_is_an_error
    assert_raises(ArgumentError) { Morfo.trailing_zeros(-1) }
    assert_raises(ArgumentError) { Morfo.trailing_zeros(-8) }
    assert_raises(ArgumentError) { Morfo.trailing_zeros(-(2**100)) }
  end

  def test_a_non_integer_is_a_type_error
    assert_raises(TypeError) { Morfo.trailing_zeros(4.0) }
    assert_raises(TypeError) { Morfo.trailing_zeros("4") }
    assert_raises(TypeError) { Morfo.trailing_zeros(nil) }
  end

  # Ruby has accepted Integer#popcount (Feature #20163), so this port must not
  # ship the name — the language is about to take it.
  def test_popcount_is_not_shipped
    refute_respond_to Morfo, :popcount
  end
end
