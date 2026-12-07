# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

# The Concern rows that state a cost, counted: comparisons through a counting
# element, calls through a counting block, method calls through TracePoint,
# objects through GC.stat, and growth when the input doubles. Nothing here
# measures time.
class CostTest < Minitest::Test
  include StdinSupport

  # An element whose <=> counts, sharing +counter+ with every other.
  CountingItem = Struct.new(:value, :counter) do
    def <=>(other)
      counter[0] += 1
      value <=> other.value
    end
  end

  def items(values, counter) = values.map { |v| CountingItem.new(v, counter) }

  def count_comparisons(values, &block)
    counter = [0]
    block.call(items(values, counter))
    counter[0]
  end

  # McIlroy's killer adversary: it decides each element's place as late as it
  # can, against whichever is being compared, driving a quicksort to its worst.
  class Adversary
    GAS = Float::INFINITY
    attr_reader :comparisons

    Item = Struct.new(:id, :adversary) do
      def <=>(other) = adversary.compare(id, other.id)
    end

    def initialize(n)
      @values = Array.new(n, GAS)
      @solid = 0
      @candidate = 0
      @comparisons = 0
    end

    def compare(x, y)
      @comparisons += 1
      if @values[x] == GAS && @values[y] == GAS
        if x == @candidate
          @values[x] = @solid
        else
          @values[y] = @solid
        end
        @solid += 1
      end
      if @values[x] == GAS
        @candidate = x
      elsif @values[y] == GAS
        @candidate = y
      end
      @values[x] <=> @values[y]
    end
  end

  # What the interpreter runs as an instruction of its own on Integers, Floats,
  # Strings and Arrays, with no method call. A tracer is told of each as if it
  # were one.
  INSTRUCTIONS = %i[+ - * / % == != < <= > >= << [] []= ! & | size length empty? nil? succ].freeze

  # The methods the block calls, those instructions aside.
  def method_calls
    count = 0
    trace = TracePoint.new(:call, :c_call) { |tp| count += 1 unless INSTRUCTIONS.include?(tp.method_id) }
    trace.enable { yield }
    count
  end

  def allocated_objects
    GC.disable
    before = GC.stat(:total_allocated_objects)
    yield
    GC.stat(:total_allocated_objects) - before
  ensure
    GC.enable
  end

  # The objects the block allocates on its second run, so it must do the same
  # on both. The first run of a path fills the interpreter's method and
  # constant caches, which are objects as well: up to ten when no test has
  # run that path before this one, which is a matter of the run's seed.
  def allocated_objects_once_warm(&block)
    allocated_objects(&block)
    allocated_objects(&block)
  end

  # --- reduce_many: O(n*k) operation calls, O(k) space, one traversal ------

  def test_reduce_many_calls_each_operation_once_per_element
    [[0, 3], [1, 1], [17, 1], [17, 8], [1000, 5], [2000, 5]].each do |n, k|
      calls = Array.new(k, 0)
      folds = (0...k).flat_map do |f|
        [->(a, x) { calls[f] += 1; a + x }, 0]
      end
      Morfo.reduce_many((0...n).to_a, *folds)
      assert_equal Array.new(k, n), calls, "n = #{n}, k = #{k}"
    end
  end

  def test_reduce_many_is_one_traversal
    each_calls = 0
    source = Object.new
    source.define_singleton_method(:each) do |&block|
      each_calls += 1
      [1, 2, 3].each(&block)
    end
    Morfo.reduce_many(source, ->(a, x) { a + x }, 0, ->(a, x) { a * x }, 1)
    assert_equal 1, each_calls
  end

  # Holding on to the input would be O(n) space. It may not: each element is
  # asked for only after every fold has taken the one before.
  def test_reduce_many_buffers_nothing_of_the_input
    log = []
    source = Enumerator.new do |y|
      3.times do |i|
        log << [:yield, i]
        y << i
      end
    end
    folds = [:a, :b].flat_map do |name|
      [lambda { |acc, x|
        log << [name, x]
        acc
      }, nil]
    end
    Morfo.reduce_many(source, *folds)
    assert_equal [
      [:yield, 0], [:a, 0], [:b, 0],
      [:yield, 1], [:a, 1], [:b, 1],
      [:yield, 2], [:a, 2], [:b, 2]
    ], log
  end

  # --- merge: O(n + m) comparisons, O(n + m) space --------------------------

  def test_merge_comparisons_reach_n_plus_m_minus_one_only_when_alternating
    [1, 8, 100, 200].each do |n|
      a = Array.new(n) { 2 * it }
      b = Array.new(n) { 2 * it + 1 }
      assert_equal 2 * n - 1, count_comparisons(a) { |x| Morfo.merge(x, items(b, x.first.counter)) }
    end
  end

  # With one side used up there is nothing left to compare.
  def test_merge_stops_comparing_when_a_side_runs_out
    counter = [0]
    assert_equal 101, Morfo.merge(items([0], counter), items((1..100).to_a, counter)).size
    assert_equal 1, counter[0]
    counter = [0]
    Morfo.merge(items((1..100).to_a, counter), [])
    assert_equal 0, counter[0]
    Morfo.merge([], items((1..100).to_a, counter))
    assert_equal 0, counter[0]
  end

  # Disjoint inputs: the smaller side's length of comparisons, not a sort.
  def test_merge_comparisons_on_disjoint_inputs_are_the_shorter_length
    a = (0...500).to_a
    b = (500...2000).to_a
    counter = [0]
    Morfo.merge(items(a, counter), items(b, counter))
    assert_equal 500, counter[0]
  end

  def test_merge_comparisons_grow_linearly
    rng = Random.new(20_261_118)
    make = ->(n) { Array.new(n) { rng.rand(1_000_000) }.sort }
    counts = [10_000, 20_000].map do |n|
      counter = [0]
      Morfo.merge(items(make[n], counter), items(make[n], counter))
      counter[0]
    end
    assert_operator counts[1].to_f / counts[0], :<, 2.1, counts.inspect
  end

  # Array#sort compares two Integers without calling a method. A merge that
  # calls two for each element it places is slower than (a + b).sort, however
  # few comparisons it makes: one call, the <=>, is what the order costs.
  def test_merge_calls_one_method_for_each_element_it_compares
    rng = Random.new(20_261_209)
    [1_000, 50_000].each do |n|
      a = Array.new(n) { rng.rand(1_000_000) }.sort
      b = Array.new(n) { rng.rand(1_000_000) }.sort
      assert_operator method_calls { Morfo.merge(a, b) }, :<=, 2 * n + 16, "n = #{n}"
    end
  end

  # One result Array of n + m, whatever the sizes; nothing per element.
  def test_merge_allocates_a_constant_number_of_objects
    [2_000, 4_000, 8_000].each do |n|
      a = Array.new(n) { 2 * it }
      b = Array.new(n) { 2 * it + 1 }
      count = allocated_objects_once_warm { Morfo.merge(a, b) }
      assert_operator count, :<=, 8, "n = #{n}"
    end
  end

  # --- zip_longest: O(max(n, m)) --------------------------------------------

  def test_zip_longest_allocates_one_pair_per_position
    [[0, 0], [100, 0], [0, 100], [1000, 400], [2000, 800]].each do |n, m|
      a = Array.new(n, 1)
      b = Array.new(m, 2)
      count = allocated_objects_once_warm { Morfo.zip_longest(a, b, 0) }
      longest = [n, m].max
      assert_operator count, :>=, longest, "n = #{n}, m = #{m}"
      assert_operator count, :<=, longest + 8, "n = #{n}, m = #{m}"
    end
  end

  def test_zip_longest_never_compares_or_reads_an_element
    spy = Class.new do
      def <=>(_) = raise("compared")
      def ==(_) = raise("compared")
    end.new
    assert_equal 2, Morfo.zip_longest([spy, spy], [spy], spy).size
  end

  # --- nth_element: O(n) on average, O(n log n) at worst, O(1) extra -------

  def random_input(n, seed) = Random.new(seed).then { |rng| Array.new(n) { rng.rand(1_000_000) } }

  # "On average" is a statement about many runs, so the mean of several seeds.
  def test_nth_element_comparisons_are_linear_on_random_input
    means = [4_096, 8_192, 16_384].map do |n|
      runs = (1..9).map do |run|
        seed = 20_261_119 + n + run
        comparisons = count_comparisons(random_input(n, seed)) { |x| Morfo.nth_element(x, n / 2) }
        assert_operator comparisons, :<=, 12 * n, "n = #{n}, seed #{seed}"
        comparisons
      end
      runs.sum.to_f / runs.size
    end
    assert_operator means[1] / means[0], :<, 2.4, means.inspect
    assert_operator means[2] / means[1], :<, 2.4, means.inspect
  end

  def test_nth_element_comparisons_are_linear_on_shapes_with_a_good_pivot
    [
      ["sorted", ->(n) { (0...n).to_a }],
      ["reversed", ->(n) { (0...n).to_a.reverse }],
      ["all equal", ->(n) { Array.new(n, 7) }],
      ["two values", ->(n) { Array.new(n) { it % 2 } }]
    ].each do |name, make|
      n = 8_192
      [0, n / 2, n - 1].each do |k|
        comparisons = count_comparisons(make[n]) { |x| Morfo.nth_element(x, k) }
        assert_operator comparisons, :<=, 8 * n, "#{name}, k = #{k}"
      end
    end
  end

  # Median-of-three picks the smallest of an organ pipe: a plain input that
  # lands on the worst case, so it answers to the worst-case bound, n log n.
  def test_nth_element_organ_pipe_answers_to_the_worst_case_bound
    [4_096, 8_192].each do |n|
      values = (0...n / 2).to_a + (0...n - n / 2).to_a.reverse
      comparisons = count_comparisons(values) { |x| Morfo.nth_element(x, n / 2) }
      assert_operator comparisons, :<=, 8 * n * Math.log2(n), "n = #{n}"
    end
  end

  def adversary_comparisons(n, k)
    adversary = Adversary.new(n)
    values = Array.new(n) { |i| Adversary::Item.new(i, adversary) }
    got = Morfo.nth_element(values, k)
    assert_same values[k], got
    adversary.comparisons
  end

  # Without the sort fallback this input is quadratic. With it, the worst
  # case stays n log n: the bound is the shape, and 8 what the doc's constant
  # has to be below for that shape on a fallback that is itself n log n.
  def test_nth_element_worst_case_is_n_log_n_under_an_adversary
    [4_096, 8_192].each do |n|
      [0, n / 2].each do |k|
        comparisons = adversary_comparisons(n, k)
        assert_operator comparisons, :<=, 8 * n * Math.log2(n), "n = #{n}, k = #{k}"
      end
    end
    counts = [4_096, 8_192].map { |n| adversary_comparisons(n, n / 2) }
    assert_operator counts[1].to_f / counts[0], :<, 2.6, counts.inspect
  end

  # The doc's fallback: at most 2 log2 n levels, however nasty the input. The
  # loop has no recursion to overflow; this counts Ruby stack frames at the
  # deepest comparison, which would grow with n if any partition recursed.
  def test_nth_element_stack_depth_does_not_grow_with_the_input
    depth_at = lambda do |n|
      deepest = 0
      klass = Struct.new(:value) do
        define_method(:<=>) do |other|
          depth = caller_locations(0).size
          deepest = depth if depth > deepest
          value <=> other.value
        end
      end
      values = Array.new(n) { |i| klass.new(i * 7919 % n) }
      Morfo.nth_element(values, n / 2)
      deepest
    end
    assert_equal depth_at[1_000], depth_at[64_000]
  end

  # The sorts the block asks an Array for, by name.
  def sorts_called
    names = []
    trace = TracePoint.new(:c_call) { |tp| names << tp.method_id if %i[sort sort!].include?(tp.method_id) }
    trace.enable { yield }
    names
  end

  # O(1) extra space on the path that does not fall back to sorting. Elements
  # that are neither numbers nor strings are on it from end to end: no length
  # of them is short enough to sort, and these inputs stop before the depth
  # runs out. Integers are on it down to a range under nth_sort_below, whose
  # one sort is a handful of objects whatever the size; an array that starts
  # under that length is sorted whole and selects nothing.
  #
  # Each input runs twice from one call site. The first run tells which sorts
  # its path asks for, and fills the interpreter's method and constant caches,
  # which are objects as well: ten or so when no test has called nth_element
  # before this one, which is a matter of the run's seed. The second run is
  # the one counted.
  def test_nth_element_allocates_a_constant_number_of_objects
    comparable = Struct.new(:value) do
      def <=>(other) = value <=> other.value
    end
    count = ->(values, k) { allocated_objects { Morfo.nth_element(values, k) } }
    [
      ["objects", [4_096, 8_192, 16_384], ->(v) { comparable.new(v) }, []],
      ["Integer", [32_768, 65_536, 131_072], ->(v) { v }, [:sort]]
    ].each do |name, sizes, make, sorts|
      sizes.each do |n|
        values = random_input(n, 20_261_120 + n).map(&make)
        assert_equal sorts, sorts_called { count[values.dup, n / 2] }, "#{name}, n = #{n}"
        assert_operator count[values, n / 2], :<=, 8, "#{name}, n = #{n}"
      end
    end
  end

  # Array#sort compares two Integers or two Floats without calling a method, so
  # a selection that calls one for each comparison loses to sort![k] on the very
  # arrays it is for. On numbers it calls none for an element, only a few for
  # each pivot: under a hundredth of the elements here, where one call for a
  # comparison would be some three times their number.
  def test_nth_element_on_numbers_calls_no_method_for_each_element
    rng = Random.new(20_261_210)
    n = 100_000
    {
      "Integer" => Array.new(n) { rng.rand(1_000_000_000) },
      "Float" => Array.new(n) { rng.rand }
    }.each do |name, values|
      [n / 10, n / 2].each do |k|
        copy = values.dup
        assert_operator method_calls { Morfo.nth_element(copy, k) }, :<=, n / 100, "#{name}, k = #{k}"
      end
    end
  end

  # --- trailing_zeros: O(1) -------------------------------------------------

  # A loop over the bits would allocate at each step; the one expression
  # allocates its handful, whatever the size of the integer.
  def test_trailing_zeros_allocates_a_constant_number_of_objects_at_any_size
    counts = [2**64, 2**1_000, 2**100_000, 3 * 2**100_000].map do |n|
      allocated_objects_once_warm { Morfo.trailing_zeros(n) }
    end
    assert_operator counts.max, :<=, 8, counts.inspect
  end

  # --- read and readln: linear in the input --------------------------------

  def test_gets_is_asked_once_per_line_and_once_for_the_end
    [1, 10, 200].each do |n|
      feed = LineFeed.new(Array.new(n) { "1 2\n" })
      with_stdin(feed) { assert_equal 2 * n, read_all_tokens.size }
      assert_equal n + 1, feed.gets_calls, "n = #{n}"
    end
  end

  # A line is split once and its tokens handed out of the Array: what a token
  # costs is the cast and the check that $stdin is still the same, not a
  # search of the line for its two ends.
  def test_n_tokens_cost_two_calls_each
    n = 5_000
    [("7 " * n), ("7\n" * n)].each do |input|
      calls = with_stdin(input) { method_calls { Morfo.read(n) { |s| s } } }
      assert_operator calls, :<=, 2 * n + 4 * input.count("\n") + 20, input[0, 4].inspect
    end
  end

  def test_one_token_at_a_time_costs_four_calls_each
    n = 5_000
    calls = with_stdin("7 " * n) { method_calls { n.times { Morfo.read { |s| s } } } }
    assert_operator calls, :<=, 4 * n + 20
  end

  def test_skipping_tokens_costs_no_call_per_token
    n = 5_000
    calls = with_stdin("#{"7 " * n}\n8\n") { method_calls { Morfo.skip_input(n) } }
    assert_operator calls, :<=, 20
  end

  def test_objects_allocated_by_read_grow_linearly_with_the_tokens
    counts = [10_000, 20_000].map do |n|
      input = "7 " * n
      with_stdin(input) { allocated_objects { Morfo.read(n) { |s| s } } }
    end
    assert_operator counts[1].to_f / counts[0], :<, 2.3, counts.inspect
  end

  def test_objects_allocated_by_readln_grow_linearly_with_the_tokens
    counts = [10_000, 20_000].map do |n|
      input = "#{"7 " * n}\n"
      with_stdin(input) { allocated_objects { Morfo.readln { |s| s } } }
    end
    assert_operator counts[1].to_f / counts[0], :<, 2.3, counts.inspect
  end
end
