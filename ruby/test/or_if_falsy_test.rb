# frozen_string_literal: true

require "minitest/autorun"
require "bigdecimal"
require_relative "support"

class OrIfFalsyTest < Minitest::Test
  FALLBACK = "fallback".freeze

  # A collection of the caller's own, from the doc.
  class Basket
    def initialize(size) = @size = size
    def empty? = @size.zero?
  end

  def assert_falsy(value)
    assert_equal FALLBACK, Morfo.or_if_falsy(value, FALLBACK), "#{value.inspect} is falsy"
  end

  def assert_truthy(value)
    assert_same value, Morfo.or_if_falsy(value, FALLBACK), "#{value.inspect} is truthy"
  end

  # --- the falsy set, every row of the doc's table ------------------------

  def test_null
    assert_falsy nil
  end

  def test_boolean
    assert_falsy false
    assert_truthy true
  end

  def test_numeric_zero_of_every_numeric_type
    [0, -0, 0.0, -0.0, 0r, Complex(0, 0), Rational(0, 5), BigDecimal("0"), BigDecimal("0.00"), BigDecimal("-0")].each do |zero|
      assert_falsy zero
    end
  end

  def test_a_numeric_subclass_is_asked_its_zero
    zero = Class.new(Numeric) { def zero? = true }.new
    nonzero = Class.new(Numeric) { def zero? = false }.new
    assert_falsy zero
    assert_truthy nonzero
  end

  def test_empty_string
    assert_falsy ""
    assert_falsy String.new
  end

  def test_empty_collections
    assert_falsy []
    assert_falsy({})
    assert_falsy Set.new
    assert_falsy Queue.new
  end

  # Ruby asks empty?, whoever answers it.
  def test_a_class_of_the_callers_own_answers_for_itself
    assert_falsy Basket.new(0)
    assert_truthy Basket.new(2)
  end

  def test_an_empty_symbol_answers_empty
    assert_falsy :""
    assert_truthy :a
  end

  # --- everything else is truthy ------------------------------------------

  def test_nan_is_truthy
    got = Morfo.or_if_falsy(Float::NAN, FALLBACK)
    assert_predicate got, :nan?
  end

  def test_non_zero_numbers
    [1, -1, 0.1, -1e-320, Float::INFINITY, -Float::INFINITY, 1r / 3, Complex(0, 1), 2**100, BigDecimal("0.001")].each do |value|
      assert_truthy value
    end
  end

  def test_strings_that_only_look_empty
    ["0", " ", "false", "\0", "nil"].each { assert_truthy it }
  end

  def test_populated_containers_whatever_they_hold
    [[nil], [false], [0], [[]], { nil => nil }, Set[nil]].each { assert_truthy it }
  end

  def test_other_objects
    [Object.new, Time.at(0), Class, Morfo, 1..2, :a].each { assert_truthy it }
  end

  # A type with no empty? is not asked anything else: zero? is Numeric's,
  # not a protocol.
  def test_an_object_with_zero_but_no_empty_is_truthy
    assert_truthy Class.new { def zero? = true }.new
  end

  # The doc's falsy table has false, and an object is not false because its
  # own == says so. A common == reads the other's fields and raises on false.
  def test_an_objects_own_equality_does_not_make_it_false
    always_equal = Class.new { def ==(_other) = true }.new
    point = Class.new do
      attr_reader :x

      def initialize(x) = @x = x
      def ==(other) = x == other.x
    end.new(1)
    assert_truthy always_equal
    assert_truthy point
  end

  # --- the return ---------------------------------------------------------

  def test_the_first_truthy_of_many
    assert_equal 7, Morfo.or_if_falsy(nil, false, 0, "", [], {}, 7, 8)
  end

  def test_with_none_truthy_the_last_argument_itself
    last = []
    assert_same last, Morfo.or_if_falsy(nil, 0, "", {}, last)
    assert_equal 0, Morfo.or_if_falsy(0)
    assert_equal false, Morfo.or_if_falsy(nil, false)
    assert_nil Morfo.or_if_falsy(0, nil)
  end

  def test_no_arguments_answers_nil_rather_than_raising
    assert_nil Morfo.or_if_falsy
  end

  def test_a_lone_truthy_argument
    assert_equal 5, Morfo.or_if_falsy(5)
  end

  def test_the_answer_is_the_argument_itself
    value = [1]
    assert_same value, Morfo.or_if_falsy(nil, value)
  end

  def test_arguments_may_mix_types
    assert_equal "Bon Appetit", Morfo.or_if_falsy(0, "Bon Appetit", 3)
    assert_equal 2.5, Morfo.or_if_falsy("", [], 2.5, :x)
  end

  def test_later_arguments_are_not_asked
    spy = Class.new { def empty? = raise("asked") }.new
    assert_equal 1, Morfo.or_if_falsy(1, spy)
  end

  def test_the_test_is_private
    refute_respond_to Morfo, :falsy?
    assert_includes Morfo.private_methods(false), :falsy?
    assert Morfo::VERSION.frozen?
  end
end
