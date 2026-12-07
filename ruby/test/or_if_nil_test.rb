# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

class OrIfNilTest < Minitest::Test
  # The doc's own lines.
  def test_only_nil_triggers_the_fallback
    assert_equal 0, Morfo.or_if_nil(nil, 0, 10)
    assert_equal "", Morfo.or_if_nil("", "default")
    assert_equal "default", Morfo.or_if_nil(nil, "default")
  end

  def test_values_every_falsy_rule_would_refuse_are_values_here
    [false, 0, -0.0, 0r, "", [], {}, Set.new, :"", Float::NAN].each do |value|
      got = Morfo.or_if_nil(nil, value, 1)
      assert_same value, got, value.inspect
    end
  end

  def test_the_first_non_nil_of_many
    assert_equal 3, Morfo.or_if_nil(*([nil] * 1000), 3, 4)
  end

  def test_all_nil_answers_nil
    assert_nil Morfo.or_if_nil(nil)
    assert_nil Morfo.or_if_nil(nil, nil, nil)
  end

  def test_no_arguments_answers_nil_rather_than_raising
    assert_nil Morfo.or_if_nil
  end

  def test_the_answer_is_the_argument_itself
    value = "x"
    assert_same value, Morfo.or_if_nil(nil, value)
  end

  def test_arguments_may_mix_types
    assert_equal :a, Morfo.or_if_nil(nil, :a, 1, "b")
    assert_equal 1.5, Morfo.or_if_nil(1.5, :a)
  end

  # It looks at no argument after the answer.
  def test_later_arguments_are_not_touched
    spy = Class.new { def nil? = raise("asked") }.new
    assert_equal 1, Morfo.or_if_nil(1, spy)
  end
end
