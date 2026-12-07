# frozen_string_literal: true

require "minitest/autorun"
require_relative "../lib/morfo"

class ZipLongestTest < Minitest::Test
  def test_fills_the_shorter_side
    assert_equal [[1, 4], [2, 5], [3, 0]], Morfo.zip_longest([1, 2, 3], [4, 5], 0)
    assert_equal [[1, 4], [-1, 5], [-1, 6]], Morfo.zip_longest([1], [4, 5, 6], -1)
  end

  def test_equal_lengths_use_no_fill
    assert_equal [[1, 3], [2, 4]], Morfo.zip_longest([1, 2], [3, 4], 9)
  end

  def test_fill_defaults_to_nil
    assert_equal [[1, 4], [nil, 5]], Morfo.zip_longest([1], [4, 5])
  end

  def test_one_or_both_empty
    assert_equal [[0, 7], [0, 8]], Morfo.zip_longest([], [7, 8], 0)
    assert_equal [[7, 0], [8, 0]], Morfo.zip_longest([7, 8], [], 0)
    assert_equal [], Morfo.zip_longest([], [], 0)
    assert_equal [], Morfo.zip_longest([], [])
  end

  # Ruby has no element type to share; any values pair, nil included.
  def test_any_values_pair
    assert_equal [["a", 1], [nil, :x], ["-", 2.5]],
                 Morfo.zip_longest(["a", nil], [1, :x, 2.5], "-")
  end

  def test_the_inputs_are_never_modified
    a = [1, 2, 3]
    b = [4]
    Morfo.zip_longest(a, b, 0)
    assert_equal [1, 2, 3], a
    assert_equal [4], b
  end

  def test_takes_anything_with_to_a
    assert_equal [[1, 4], [2, 5], [3, nil]], Morfo.zip_longest(1..3, [4, 5].each)
  end

  def test_agrees_with_an_index_loop_on_random_input
    rng = Random.new(20_261_111)
    2_000.times do
      a = Array.new(rng.rand(0..15)) { rng.rand(100) }
      b = Array.new(rng.rand(0..15)) { rng.rand(100) }
      fill = rng.rand(1000)
      longest = [a.size, b.size].max
      want = (0...longest).map do |i|
        [i < a.size ? a[i] : fill, i < b.size ? b[i] : fill]
      end
      got = Morfo.zip_longest(a, b, fill)
      assert_equal longest, got.size
      assert_equal want, got
    end
  end
end
