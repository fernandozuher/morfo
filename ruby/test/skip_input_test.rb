# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

class SkipInputTest < Minitest::Test
  include StdinSupport

  def test_skips_one_token_by_default_and_answers_nil
    with_stdin("1 2\n") do
      assert_nil Morfo.skip_input
      assert_equal 2, Morfo.read(&:to_i)
    end
  end

  def test_skips_a_count_of_tokens_across_lines
    with_stdin("1 2\n\n3 4\n") do
      assert_nil Morfo.skip_input(3)
      assert_equal 4, Morfo.read(&:to_i)
    end
  end

  def test_a_count_of_zero_skips_nothing
    with_stdin("1\n") do
      assert_nil Morfo.skip_input(0)
      assert_equal 1, Morfo.read(&:to_i)
    end
  end

  def test_past_the_end_is_an_eof_error
    with_stdin("") { assert_exactly_raises(EOFError) { Morfo.skip_input } }
    with_stdin("1\n") { assert_exactly_raises(EOFError) { Morfo.skip_input(2) } }
    with_stdin("  \n") { assert_exactly_raises(EOFError) { Morfo.skip_input } }
  end

  # What a negative count should do is written up in the findings; under any
  # answer it must not eat input.
  def test_a_negative_count_consumes_nothing
    with_stdin("1\n") do
      begin
        Morfo.skip_input(-1)
      rescue StandardError
        nil
      end
      assert_equal 1, Morfo.read(&:to_i)
    end
  end

  # The count is not allocated for: it runs out with the input, however large.
  def test_an_enormous_count_stops_at_the_end_of_input
    with_stdin("1 2\n") { assert_exactly_raises(EOFError) { Morfo.skip_input(2**70) } }
  end

  def test_a_count_that_is_no_number_raises
    with_stdin("1\n") { assert_raises(NoMethodError, TypeError) { Morfo.skip_input("1") } }
    with_stdin("1\n") { assert_raises(NoMethodError, TypeError) { Morfo.skip_input(nil) } }
  end

  def test_skip_input_ln_discards_a_line_and_answers_nil
    with_stdin("1 2\n3\n") do
      assert_nil Morfo.skip_input_ln
      assert_equal 3, Morfo.read(&:to_i)
    end
  end

  def test_skip_input_ln_takes_the_rest_of_a_started_line
    with_stdin("1 2 3\n4\n") do
      Morfo.skip_input
      Morfo.skip_input_ln
      assert_equal 4, Morfo.read(&:to_i)
    end
  end

  # The doc: "skip_input_ln on a blank line consumes the next non-blank one instead".
  def test_skip_input_ln_on_a_blank_line_takes_the_next_non_blank_one
    with_stdin("\n\n1 2\n3\n") do
      Morfo.skip_input_ln
      assert_equal 3, Morfo.read(&:to_i)
    end
  end

  # Same rule when a token has just ended a line: the newline is whitespace.
  def test_skip_input_ln_after_a_token_that_ended_its_line
    with_stdin("1\n2 3\n4\n") do
      Morfo.read(&:to_i)
      Morfo.skip_input_ln
      assert_equal 4, Morfo.read(&:to_i)
    end
  end

  def test_skip_input_ln_handles_crlf_and_no_final_newline
    with_stdin("1 2\r\n3\r\n") do
      Morfo.skip_input_ln
      assert_equal 3, Morfo.read(&:to_i)
    end
    with_stdin("1 2") do
      assert_nil Morfo.skip_input_ln
      assert_exactly_raises(EOFError) { Morfo.read(&:to_i) }
    end
  end

  def test_skip_input_ln_past_the_end_is_an_eof_error
    ["", " \n\n"].each do |input|
      with_stdin(input) { assert_exactly_raises(EOFError) { Morfo.skip_input_ln } }
    end
  end

  def test_skipping_never_casts_so_a_bad_token_is_no_error
    with_stdin("not-a-number 1\nalso bad\n2\n") do
      Morfo.skip_input
      assert_equal 1, Morfo.read(&:to_i)
      Morfo.skip_input_ln
      assert_equal 2, Morfo.read(&:to_i)
    end
  end

  def test_skipping_pulls_a_line_only_when_needed
    feed = LineFeed.new(["1 2\n", "3\n"])
    with_stdin(feed) do
      Morfo.skip_input
      assert_equal 1, feed.gets_calls
      Morfo.skip_input_ln
      assert_equal 1, feed.gets_calls
      Morfo.skip_input_ln
      assert_equal 2, feed.gets_calls
    end
  end

  def test_a_very_long_line_is_skipped_whole
    with_stdin("#{"x " * 500_000}\n7\n") do
      Morfo.skip_input_ln
      assert_equal 7, Morfo.read(&:to_i)
    end
  end

  def test_tokens_with_nul_and_binary_bytes_are_skipped
    with_stdin("a\0b 1\n") do
      Morfo.skip_input
      assert_equal 1, Morfo.read(&:to_i)
    end
    with_stdin("\xFF\xFE 2\n".b) do
      Morfo.skip_input
      assert_equal 2, Morfo.read(&:to_i)
    end
  end
end
