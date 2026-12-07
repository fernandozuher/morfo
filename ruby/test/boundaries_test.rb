# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

# merge, zip_longest, nth_element and trailing_zeros at the edges their own test
# files do not reach: huge values, foreign receivers, inconsistent orderings.
class BoundariesTest < Minitest::Test
  # An element that compares by +key+ and carries where it came from.
  Tagged = Struct.new(:key, :side, :index) do
    def <=>(other) = key <=> other.key
  end

  # --- merge ---------------------------------------------------------------

  # Every pair of sorted lists of up to four elements over three values, each
  # element tagged, against a stable reference: the shared table cannot see
  # which of two equal elements came first.
  def test_merge_is_stable_on_every_small_input
    lists = (0..4).flat_map { |n| [0, 1, 2].repeated_combination(n).to_a }
    lists.product(lists).each do |a, b|
      tagged_a = a.each_with_index.map { |key, i| Tagged.new(key, :a, i) }
      tagged_b = b.each_with_index.map { |key, i| Tagged.new(key, :b, i) }
      want = (tagged_a + tagged_b).sort_by { |t| [t.key, t.side == :a ? 0 : 1, t.index] }
      got = Morfo.merge(tagged_a, tagged_b)
      assert_equal want, got, "#{a.inspect} + #{b.inspect}"
    end
  end

  def test_merge_keeps_the_elements_themselves
    x = +"a"
    y = +"b"
    got = Morfo.merge([x], [y])
    assert_same x, got[0]
    assert_same y, got[1]
  end

  def test_merge_of_frozen_inputs
    a = [1, 3].freeze
    b = [2].freeze
    assert_equal [1, 2, 3], Morfo.merge(a, b)
  end

  def test_merge_result_is_not_an_alias_of_a_lone_input
    a = [1, 2]
    got = Morfo.merge(a, [])
    refute_same a, got
    got << 3
    assert_equal [1, 2], a
    assert_equal [], Morfo.merge([], [])
    refute_same Morfo.merge([], []), Morfo.merge([], [])
  end

  def test_merge_takes_each_input_once_through_to_a
    once = Class.new do
      attr_reader :calls

      def initialize(items) = (@items = items; @calls = 0)

      def to_a
        @calls += 1
        @items
      end
    end
    a = once.new([1, 3])
    b = once.new([2])
    assert_equal [1, 2, 3], Morfo.merge(a, b)
    assert_equal [1, 1], [a.calls, b.calls]
  end

  def test_merge_of_a_once_only_enumerator
    a = Enumerator.new { |y| [1, 3].each { y << it } }
    b = [2, 4].each
    assert_equal [1, 2, 3, 4], Morfo.merge(a, b)
  end

  def test_merge_huge_integers_and_mixed_numerics
    big = 2**4000
    assert_equal [-big, 1, 2.5, 3r, big, big + 1], Morfo.merge([-big, 2.5, big], [1, 3r, big + 1])
  end

  # An endless range has no to_a. It must say so, not spin.
  def test_merge_of_an_endless_range_raises
    assert_raises(RangeError) { Morfo.merge(1.., [1]) }
  end

  def test_merge_of_something_with_no_to_a_raises
    assert_raises(NoMethodError) { Morfo.merge(5, [1]) }
    # nil.to_a is [], and a missing Array is not an empty one.
    [[nil, [1]], [[1], nil], [nil, nil]].each do |a, b|
      error = assert_raises(TypeError) { Morfo.merge(a, b) }
      assert_includes error.message, "Morfo.merge"
      error = assert_raises(TypeError) { Morfo.zip_longest(a, b) }
      assert_includes error.message, "Morfo.zip_longest"
      assert_raises(TypeError) { Morfo.zip_longest(a, b, 0) }
    end
  end

  def test_merge_of_nil_elements_is_incomparable
    assert_raises(ArgumentError) { Morfo.merge([1], [nil]) }
  end

  # The class named is what comparison failed, as Array#sort says it.
  def test_merge_incomparable_says_which
    error = assert_raises(ArgumentError) { Morfo.merge([1], ["a"]) }
    assert_includes error.message, "comparison of String with Integer failed"
  end

  def test_merge_of_long_inputs
    a = (0...200_000).step(2).to_a
    b = (1...200_000).step(2).to_a
    assert_equal (0...200_000).to_a, Morfo.merge(a, b)
  end

  # --- zip_longest ---------------------------------------------------------

  def test_zip_longest_puts_the_one_fill_object_in_every_gap
    fill = Object.new
    got = Morfo.zip_longest([1, 2, 3], [], fill)
    got.each { |_, right| assert_same fill, right }
    got = Morfo.zip_longest([], [1, 2], fill)
    got.each { |left, _| assert_same fill, left }
  end

  def test_zip_longest_explicit_nil_and_false_fill
    assert_equal [[1, nil]], Morfo.zip_longest([1], [], nil)
    assert_equal [[1, false]], Morfo.zip_longest([1], [], false)
  end

  def test_zip_longest_keeps_the_elements_themselves
    x = +"x"
    got = Morfo.zip_longest([x], [])
    assert_same x, got[0][0]
  end

  def test_zip_longest_of_frozen_inputs
    assert_equal [[1, 2], [3, nil]], Morfo.zip_longest([1, 3].freeze, [2].freeze)
  end

  def test_zip_longest_pairs_are_arrays_of_two_each_new
    got = Morfo.zip_longest([1, 2], [3])
    got.each { |pair| assert_instance_of Array, pair; assert_equal 2, pair.size }
    refute_same got[0], got[1]
  end

  def test_zip_longest_takes_each_input_once
    a = Enumerator.new { |y| [1, 2].each { y << it } }
    assert_equal [[1, 9], [2, 0]], Morfo.zip_longest(a, [9], 0)
  end

  def test_zip_longest_of_a_hash
    assert_equal [[[:a, 1], nil]], Morfo.zip_longest({ a: 1 }, [])
  end

  def test_zip_longest_of_an_endless_range_raises
    assert_raises(RangeError) { Morfo.zip_longest(1.., [1]) }
  end

  def test_zip_longest_of_something_with_no_to_a_raises
    assert_raises(NoMethodError) { Morfo.zip_longest(5, []) }
  end

  def test_zip_longest_of_a_long_input
    n = 200_000
    got = Morfo.zip_longest(Array.new(n) { it }, [7], 0)
    assert_equal n, got.size
    assert_equal [0, 7], got[0]
    assert_equal [n - 1, 0], got[-1]
  end

  # --- nth_element ---------------------------------------------------------

  def test_nth_element_answers_the_element_itself
    values = [+"b", +"a"]
    got = Morfo.nth_element(values, 0)
    assert_same values[0], got
    assert_equal "a", got
  end

  def test_nth_element_keeps_the_array_object
    values = [3, 1, 2]
    id = values.object_id
    Morfo.nth_element(values, 1)
    assert_equal id, values.object_id
  end

  def test_nth_element_k_beyond_any_integer_size
    [2**64, -(2**64), 2**70, -(2**70)].each do |k|
      values = [1, 2]
      assert_exactly_raises_index_error { Morfo.nth_element(values, k) }
      assert_equal [1, 2], values
    end
  end

  def assert_exactly_raises_index_error(&block)
    error = assert_raises(IndexError, &block)
    assert_instance_of IndexError, error
  end

  def test_nth_element_k_of_every_other_type
    ["1", :a, true, 1r, [1], 1.0].each do |k|
      assert_raises(TypeError, k.inspect) { Morfo.nth_element([1, 2], k) }
    end
  end

  def test_nth_element_huge_integers
    big = 2**4000
    values = [big + 1, -big, big, 0]
    assert_equal big, Morfo.nth_element(values, 2)
  end

  def test_nth_element_strings_are_bytewise_by_spaceship
    assert_equal "Z", Morfo.nth_element(%w[a Z b], 0)
  end

  def test_nth_element_nil_elements
    assert_nil Morfo.nth_element([nil, nil, nil], 1)
    assert_raises(ArgumentError) { Morfo.nth_element([nil, 1, 2, 3], 1) }
  end

  # The order may be raised through midway; no element may vanish.
  def test_nth_element_keeps_a_permutation_when_it_raises
    values = [3, 1, "x", 2, 5, 4, 0]
    assert_raises(ArgumentError) { Morfo.nth_element(values, 3) }
    assert_equal 7, values.size
    assert_equal [0, 1, 2, 3, 4, 5, "x"], values.partition { it.is_a?(Integer) }.then { |a, b| a.sort + b }
  end

  # The comment: "The bounds keep an inconsistent <=> from running off the range."
  # Nothing here is the right order, so all it asks is an answer among the
  # elements, a permutation, and no error from indexing.
  def test_nth_element_survives_an_inconsistent_ordering
    constant = lambda { |answer|
      Struct.new(:id) { define_method(:<=>) { |_other| answer } }
    }
    rng = Random.new(20_261_116)
    random_order = Struct.new(:id) { define_method(:<=>) { |_other| [-1, 0, 1].sample(random: rng) } }
    [constant[-1], constant[0], constant[1], random_order].each do |klass|
      [1, 2, 3, 10, 257, 1024].each do |n|
        [0, n / 2, n - 1].uniq.each do |k|
          values = Array.new(n) { |i| klass.new(i) }
          got = Morfo.nth_element(values, k)
          assert_same values[k], got, "n = #{n}, k = #{k}"
          assert_equal (0...n).to_a, values.map(&:id).sort, "n = #{n}, k = #{k}"
        end
      end
    end
  end

  # --- trailing_zeros ------------------------------------------------------

  def test_trailing_zeros_on_either_side_of_the_fixnum_limit
    [2**61, 2**62, 2**63, 2**64, 2**65].each do |value|
      assert_equal Math.log2(value).to_i, Morfo.trailing_zeros(value), value.to_s
    end
    assert_equal 0, Morfo.trailing_zeros(2**62 - 1)
    assert_equal 0, Morfo.trailing_zeros(2**64 + 1)
    assert_equal 1, Morfo.trailing_zeros(2**64 + 2)
  end

  def test_trailing_zeros_of_an_enormous_integer
    assert_equal 200_000, Morfo.trailing_zeros(3 * 2**200_000)
  end

  # Against a loop that divides by two: a different route from the library's.
  def test_trailing_zeros_agrees_with_counting_divisions_on_random_bignums
    rng = Random.new(20_261_117)
    2_000.times do
      odd = rng.rand(1 << rng.rand(1..300)) | 1
      shift = rng.rand(0..300)
      n = odd << shift
      count = 0
      copy = n
      while copy.even?
        copy /= 2
        count += 1
      end
      assert_equal count, Morfo.trailing_zeros(n), n.to_s
    end
  end

  def test_trailing_zeros_of_a_type_that_converts_is_still_a_type_error
    assert_raises(TypeError) { Morfo.trailing_zeros(4r) }
    assert_raises(TypeError) { Morfo.trailing_zeros(Class.new { def to_int = 4 }.new) }
    assert_raises(TypeError) { Morfo.trailing_zeros(true) }
  end

  def test_trailing_zeros_negative_of_a_power_is_not_counted
    assert_raises(ArgumentError) { Morfo.trailing_zeros(-(2**70)) }
  end
end
