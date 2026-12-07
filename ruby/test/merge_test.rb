# frozen_string_literal: true

require "minitest/autorun"
require_relative "../lib/morfo"

class MergeTest < Minitest::Test
  def test_merges_two_sorted_arrays
    assert_equal [1, 2, 3, 4, 5, 6], Morfo.merge([1, 4, 6], [2, 3, 5])
  end

  def test_one_side_entirely_before_the_other
    assert_equal [1, 2, 3, 4], Morfo.merge([1, 2], [3, 4])
    assert_equal [1, 2, 3, 4], Morfo.merge([3, 4], [1, 2])
  end

  def test_different_lengths_and_duplicates
    assert_equal [1, 2, 3, 5, 9], Morfo.merge([5], [1, 2, 3, 9])
    assert_equal [1, 2, 2, 2, 3], Morfo.merge([1, 2, 2], [2, 3])
    assert_equal [-5, -3, 0, 7], Morfo.merge([-5, 0], [-3, 7])
  end

  def test_empty_sides
    assert_equal [1, 2], Morfo.merge([], [1, 2])
    assert_equal [1, 2], Morfo.merge([1, 2], [])
    assert_equal [], Morfo.merge([], [])
  end

  # Ties are stable: 1 and 1.0 are equal by <=> but tell apart by class.
  def test_ties_take_the_element_from_a_first
    got = Morfo.merge([1], [1.0])
    assert_equal [Integer, Float], got.map(&:class)
    got = Morfo.merge([1.0], [1])
    assert_equal [Float, Integer], got.map(&:class)
    got = Morfo.merge([1, 2r], [1.0, 2.0, 3])
    assert_equal [Integer, Float, Rational, Float, Integer], got.map(&:class)
  end

  def test_orders_by_the_spaceship_operator
    assert_equal %w[apple banana fig pear], Morfo.merge(%w[apple pear], %w[banana fig])
    assert_equal [1, 1.5, 2r, 3], Morfo.merge([1, 2r], [1.5, 3])
  end

  def test_incomparable_elements_raise_as_sort_does
    assert_raises(ArgumentError) { Morfo.merge([1, 2], ["a"]) }
    assert_raises(ArgumentError) { Morfo.merge([1.0], [Float::NAN]) }
  end

  def test_the_helper_is_private
    refute_respond_to Morfo, :merge_incomparable
  end

  def test_the_inputs_are_never_modified_and_the_result_is_new
    a = [1, 3]
    b = [2]
    got = Morfo.merge(a, b)
    assert_equal [1, 3], a
    assert_equal [2], b
    got[0] = 99
    assert_equal [1, 3], a
    refute_same a, Morfo.merge(a, [])
  end

  def test_takes_anything_with_to_a
    assert_equal [1, 2, 3, 4, 5], Morfo.merge(1..3, [4, 5].each)
  end

  def test_at_most_n_plus_m_minus_one_comparisons
    counter = Struct.new(:value, :log) do
      include Comparable

      def <=>(other)
        log << 1
        value <=> other.value
      end
    end
    rng = Random.new(20_261_108)
    200.times do
      log = []
      a = Array.new(rng.rand(0..30)) { rng.rand(20) }.sort.map { |v| counter.new(v, log) }
      b = Array.new(rng.rand(0..30)) { rng.rand(20) }.sort.map { |v| counter.new(v, log) }
      Morfo.merge(a, b)
      assert_operator log.size, :<=, [a.size + b.size - 1, 0].max
    end
  end

  # Unsorted input gives an unspecified order but every element exactly once.
  def test_unsorted_input_keeps_every_element
    rng = Random.new(20_261_109)
    500.times do
      a = Array.new(rng.rand(0..20)) { rng.rand(-10..10) }
      b = Array.new(rng.rand(0..20)) { rng.rand(-10..10) }
      assert_equal (a + b).sort, Morfo.merge(a, b).sort
    end
  end

  def test_agrees_with_concatenate_and_sort_on_random_input
    rng = Random.new(20_261_110)
    3_000.times do
      span = [2, 5, 50, 1000].sample(random: rng)
      a = Array.new(rng.rand(0..40)) { rng.rand(span) }.sort
      b = Array.new(rng.rand(0..40)) { rng.rand(span) }.sort
      assert_equal (a + b).sort, Morfo.merge(a, b)
    end
  end
end
