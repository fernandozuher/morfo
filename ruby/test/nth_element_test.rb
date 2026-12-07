# frozen_string_literal: true

require "minitest/autorun"
require_relative "../lib/morfo"

class NthElementTest < Minitest::Test
  def assert_placed(original, k, values, got)
    sorted = original.sort
    assert_equal sorted[k], got, "#{original.inspect}, k = #{k}"
    assert_equal sorted[k], values[k]
    assert_equal sorted, values.sort, "a permutation of the input"
    assert(values[0...k].all? { |x| (x <=> values[k]) <= 0 }, "nothing greater before k")
    assert(values[(k + 1)..].all? { |x| (x <=> values[k]) >= 0 }, "nothing smaller after k")
  end

  def test_returns_the_element_a_sort_would_put_at_k
    arr = [7, 2, 9, 4, 1]
    assert_equal 4, Morfo.nth_element(arr, 2)
    assert_equal 4, arr[2]
    assert_equal [1, 2], arr[0...2].sort
    assert_equal [7, 9], arr[3..].sort
  end

  def test_the_ends_and_the_median
    assert_equal 3, Morfo.nth_element([5, 3, 8], 0)
    assert_equal 8, Morfo.nth_element([5, 3, 8], 2)
    arr = [5, 3, 8, 1, 9, 2, 7]
    assert_equal 5, Morfo.nth_element(arr, arr.size / 2)
  end

  def test_rearranges_in_place
    arr = [3, 1, 2]
    Morfo.nth_element(arr, 0)
    assert_equal 1, arr[0]
    assert_equal [1, 2, 3], arr.sort
  end

  def test_a_single_element
    assert_equal 42, Morfo.nth_element([42], 0)
  end

  def test_orders_by_the_spaceship_operator
    assert_equal "kiwi", Morfo.nth_element(%w[pear fig kiwi], 1)
    assert_equal 2.5, Morfo.nth_element([3, 2.5, 1r, 4], 1)
  end

  def test_repeated_values
    [[3, 1, 3, 1, 3], [7] * 9, [0, 1] * 20].each do |original|
      original.size.times do |k|
        values = original.dup
        assert_placed original, k, values, Morfo.nth_element(values, k)
      end
    end
  end

  def test_agrees_with_sort_on_random_input
    rng = Random.new(20_261_107)
    5_000.times do
      n = rng.rand(1..60)
      span = [2, 5, n + 1, 1000].sample(random: rng)
      original = Array.new(n) { rng.rand(span) }
      k = rng.rand(n)
      values = original.dup
      assert_placed original, k, values, Morfo.nth_element(values, k)
    end
  end

  # An element with an order of its own: no class Array#sort knows how to compare.
  Boxed = Struct.new(:value) do
    def <=>(other) = other.is_a?(Boxed) ? value <=> other.value : nil
  end

  def test_agrees_with_sort_on_random_input_of_elements_with_their_own_order
    rng = Random.new(20_261_206)
    2_000.times do
      n = rng.rand(1..60)
      span = [2, 5, n + 1, 1000].sample(random: rng)
      original = Array.new(n) { Boxed.new(rng.rand(span)) }
      k = rng.rand(n)
      values = original.dup
      assert_placed original, k, values, Morfo.nth_element(values, k)
    end
  end

  # Long enough that no kind of element is handed to sort whole.
  def test_agrees_with_sort_on_long_arrays_of_numbers_and_strings
    rng = Random.new(20_261_207)
    makers = {
      "Integer" => ->(span) { rng.rand(span) },
      "Integer past 64 bits" => ->(span) { rng.rand(span) << 70 },
      "Float" => ->(span) { rng.rand(span) / 8.0 },
      "Integer, Float and Rational" => ->(span) { [rng.rand(span), rng.rand(span) / 2.0, Rational(rng.rand(span), 3)].sample(random: rng) },
      "String" => ->(span) { rng.rand(span).to_s }
    }
    makers.each do |name, make|
      [8_193, 20_000, 50_001].each do |n|
        [3, n, 1 << 40].each do |span|
          original = Array.new(n) { make[span] }
          [0, n / 10, n / 2, n - 1].each do |k|
            values = original.dup
            got = Morfo.nth_element(values, k)
            sorted = original.sort
            assert_equal sorted[k], got, "#{name}, n = #{n}, span #{span}, k = #{k}"
            assert_equal sorted, values.sort, "#{name}: a permutation of the input"
            assert(values[0...k].all? { |x| (x <=> got) <= 0 }, "#{name}: nothing greater before k")
            assert(values[(k + 1)..].all? { |x| (x <=> got) >= 0 }, "#{name}: nothing smaller after k")
          end
        end
      end
    end
  end

  def test_sorted_reversed_and_organ_pipe_inputs
    [1, 2, 3, 100, 2000, 30_000].each do |n|
      half = n / 2
      [(0...n).to_a, (0...n).to_a.reverse,
       (0...half).to_a + half.downto(0).to_a].each do |original|
        [0, n / 2, n - 1].uniq.each do |k|
          k = [k, original.size - 1].min
          values = original.dup
          assert_placed original, k, values, Morfo.nth_element(values, k)
        end
      end
    end
  end

  # A negative k is not counted from the end, as Array#[] would count it.
  def test_k_out_of_range_is_an_index_error_and_leaves_the_array_alone
    arr = [3, 1, 2]
    error = assert_raises(IndexError) { Morfo.nth_element(arr, 3) }
    assert_includes error.message, "Morfo.nth_element"
    assert_raises(IndexError) { Morfo.nth_element(arr, -1) }
    assert_raises(IndexError) { Morfo.nth_element([], 0) }
    assert_equal [3, 1, 2], arr
  end

  def test_a_non_integer_k_is_a_type_error
    assert_raises(TypeError) { Morfo.nth_element([1, 2], 1.0) }
    assert_raises(TypeError) { Morfo.nth_element([1, 2], nil) }
  end

  def test_incomparable_elements_raise_as_sort_does
    assert_raises(ArgumentError) { Morfo.nth_element([1, "a", 2, "b", 3], 2) }
    assert_raises(ArgumentError) { Morfo.nth_element([1.0, Float::NAN, 2.0], 1) }
  end

  # One element out of 20,000 that the rest cannot be compared with, wherever it is.
  def test_one_incomparable_element_in_a_long_array_raises
    rng = Random.new(20_261_208)
    n = 20_000
    [
      ["NaN among Integers", -> { rng.rand(1_000_000) }, Float::NAN],
      ["NaN among Floats", -> { rng.rand }, Float::NAN],
      ["a String among Integers", -> { rng.rand(1_000_000) }, "7"],
      ["nil among Floats", -> { rng.rand }, nil],
      ["an Integer among Strings", -> { rng.rand(1_000_000).to_s }, 7],
      ["an Integer among elements with their own order", -> { Boxed.new(rng.rand(1_000_000)) }, 7]
    ].each do |name, make, odd|
      [0, 1, n / 2, n - 2, n - 1, rng.rand(n), rng.rand(n)].each do |at|
        values = Array.new(n) { make.call }
        values[at] = odd
        assert_raises(ArgumentError, "#{name}, at #{at}") { Morfo.nth_element(values, n / 2) }
      end
    end
  end

  def test_the_helpers_are_private
    %i[nth_less nth_incomparable nth_sort_below nth_split_numbers].each { |name| refute_respond_to Morfo, name }
  end
end
