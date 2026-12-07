# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

# The shared table covers reduce_many over integer lists; these are the rows it
# cannot state. The expected answers are worked by hand, or by plain inject.
class ReduceManyTest < Minitest::Test
  ADD = ->(a, x) { a + x }

  # An Enumerable that counts its traversals and refuses a second one, the
  # once-only source the function exists for.
  class Once
    include Enumerable
    attr_reader :traversals

    def initialize(items)
      @items = items
      @traversals = 0
    end

    def each(&block)
      @traversals += 1
      raise "traversed twice" if @traversals > 1

      @items.each(&block)
    end
  end

  def test_the_doc_example_shape
    total, biggest, joined = Morfo.reduce_many(
      [1, 5, 2],
      :+.to_proc, 0,
      ->(a, v) { [a, v].max }, -Float::INFINITY,
      ->(a, v) { a + v.to_s }, ""
    )
    assert_equal [8, 5, "152"], [total, biggest, joined]
  end

  # seed
  def test_empty_input_answers_the_seeds_and_calls_no_operation
    never = ->(*) { flunk "operation called" }
    seeds = [0, "", nil, false, [1]]
    folds = seeds.flat_map { |s| [never, s] }
    got = Morfo.reduce_many([], *folds)
    assert_equal 0, got[0]
    assert_equal "", got[1]
    assert_nil got[2]
    assert_equal false, got[3]
    assert_equal [1], got[4]
  end

  def test_a_seed_of_nil_or_false_is_a_seed
    assert_equal [[nil, 1]], Morfo.reduce_many([1], ->(a, x) { [a, x] }, nil)
    assert_equal [[false, 1]], Morfo.reduce_many([1], ->(a, x) { [a, x] }, false)
  end

  # The seed is the first accumulator as it is, not a copy.
  def test_a_seed_that_the_operation_mutates_is_the_callers_object
    seed = []
    got = Morfo.reduce_many([1, 2], ->(a, x) { a << x }, seed)
    assert_same seed, got[0]
    assert_equal [1, 2], seed
  end

  # argument shape
  def test_an_operation_without_a_seed_is_an_argument_error_before_any_traversal
    source = Once.new([1, 2])
    [[ADD], [ADD, 0, ADD]].each do |folds|
      error = assert_raises(ArgumentError) { Morfo.reduce_many(source, *folds) }
      assert_instance_of ArgumentError, error
      assert_includes error.message, "alternating"
    end
    assert_equal 0, source.traversals
  end

  def test_no_folds_at_all_is_no_results
    assert_equal [], Morfo.reduce_many([1, 2])
  end

  def test_the_pairs_are_not_grouped
    assert_raises(ArgumentError, TypeError, NoMethodError) { Morfo.reduce_many([1], [ADD, 0]) }
  end

  def test_the_operation_is_anything_answering_call
    callable = Class.new { def call(a, x) = a * x }.new
    got = Morfo.reduce_many([2, 3], callable, 1, method(:twice), 0, proc { |a, x| a - x }, 0, :+.to_proc, 0)
    assert_equal [6, 10, -5, 5], got
  end

  def twice(a, x) = a + 2 * x

  # input
  def test_a_once_only_source_is_traversed_exactly_once
    source = Once.new((1..50).to_a)
    got = Morfo.reduce_many(source, ADD, 0, ->(a, _x) { a + 1 }, 0, ->(a, x) { [a, x].max }, 0)
    assert_equal [1275, 50, 50], got
    assert_equal 1, source.traversals
  end

  def test_a_real_enumerator_generator
    produced = 0
    source = Enumerator.new do |y|
      3.times do |i|
        produced += 1
        y << (i + 1)
      end
    end
    assert_equal [6, 3], Morfo.reduce_many(source, ADD, 0, ->(a, _) { a + 1 }, 0)
    assert_equal 3, produced
  end

  # Only what has been reached is asked for: the elements come one at a time.
  def test_it_stops_pulling_when_an_operation_stops_it
    produced = 0
    source = Enumerator.new do |y|
      loop do
        produced += 1
        raise "pulled past the stop" if produced > 3

        y << produced
      end
    end
    catch(:enough) do
      Morfo.reduce_many(source, ->(a, x) { x == 3 ? throw(:enough) : a + x }, 0)
    end
    assert_equal 3, produced
  end

  def test_a_lazy_enumerator
    source = (1..Float::INFINITY).lazy.map { |x| x * 2 }.first(3).each
    assert_equal [12], Morfo.reduce_many(source, ADD, 0)
    assert_equal [12], Morfo.reduce_many((1..3).lazy.map { |x| x * 2 }, ADD, 0)
  end

  def test_each_enumerable_host_shape
    assert_equal [6], Morfo.reduce_many(1..3, ADD, 0)
    assert_equal [6], Morfo.reduce_many(Set[1, 2, 3], ADD, 0)
    assert_equal [[[:a, 1], [:b, 2]]], Morfo.reduce_many({ a: 1, b: 2 }, ->(a, x) { a + [x] }, [])
  end

  def test_something_with_no_each_raises
    assert_raises(NoMethodError) { Morfo.reduce_many(5, ADD, 0) }
  end

  def test_the_input_is_left_alone
    values = [3, 1, 2].freeze
    assert_equal [6], Morfo.reduce_many(values, ADD, 0)
  end

  def test_the_result_is_a_new_array_each_call
    a = Morfo.reduce_many([], ADD, 0)
    b = Morfo.reduce_many([], ADD, 0)
    a[0] = 99
    assert_equal [0], b
  end

  # accumulator types
  def test_each_fold_keeps_its_own_type
    got = Morfo.reduce_many(
      [1, 2],
      ADD, 0,
      ->(a, x) { a + x.to_s }, "",
      ->(a, x) { a + [x] }, [],
      ->(a, x) { a.merge(x => true) }, {},
      ->(a, x) { a + x }, 0.5,
      ->(a, x) { x.even? || a }, false,
      ->(a, x) { x == 2 ? nil : a }, :kept,
      ->(a, x) { a + (2**70) * x }, 0
    )
    assert_equal [3, "12", [1, 2], { 1 => true, 2 => true }, 3.5, true, nil, 3 * 2**70], got
  end

  # arity
  [1, 2, 3, 7, 8, 9, 16, 100, 2_000].each do |k|
    define_method("test_#{k}_folds_at_once") do
      folds = (0...k).flat_map { |f| [->(a, x) { a + x * f }, f] }
      values = [1, 2, 3]
      got = Morfo.reduce_many(values, *folds)
      assert_equal k, got.size
      want = (0...k).map { |f| values.inject(f) { |a, x| a + x * f } }
      assert_equal want, got
    end
  end

  # evaluation order
  def test_left_fold_with_each_fold_applied_in_argument_order_per_element
    log = []
    first = lambda { |a, x|
      log << [:first, a, x]
      "#{a}#{x}"
    }
    second = lambda { |a, x|
      log << [:second, a, x]
      "#{a}-#{x}"
    }
    got = Morfo.reduce_many(%w[a b], first, "(", second, "[")
    assert_equal ["(ab", "[-a-b"], got
    assert_equal [
      [:first, "(", "a"], [:second, "[", "a"],
      [:first, "(a", "b"], [:second, "[-a", "b"]
    ], log
  end

  def test_an_operation_that_raises_comes_through
    custom = Class.new(StandardError)
    assert_raises(custom) { Morfo.reduce_many([1], ->(*) { raise custom }, 0) }
  end

  # A Symbol is an operation, as it is to inject(:+) and to readln(:to_i).
  def test_a_symbol_is_an_operation
    assert_equal [6, 24, "234"], Morfo.reduce_many([2, 3, 4].each, :+, -3, :*, 1, ->(a, x) { a + x.to_s }, "")
    assert_equal [6], Morfo.reduce_many([12, 18, 30], :gcd, 0)
    assert_equal [[1, 2]], Morfo.reduce_many([1, 2], :<<, [])
    assert_equal [0], Morfo.reduce_many([], :+, 0)
  end

  def test_what_is_no_operation_raises_before_anything_is_read
    read = 0
    values = Enumerator.new { |y| read += 1; y << 1 }
    [5, nil, "plus", Object.new].each do |bad|
      error = assert_raises(TypeError) { Morfo.reduce_many(values, :+, 0, bad, 0) }
      assert_includes error.message, "Morfo.reduce_many"
      assert_raises(TypeError) { Morfo.reduce_many([], bad, 0) }
    end
    assert_equal 0, read
  end

  def test_huge_integers_need_no_care
    total = Morfo.reduce_many([2**4000] * 3, ADD, 0, ->(a, x) { a * x }, 1)
    assert_equal [3 * 2**4000, 2**12_000], total
  end
end
