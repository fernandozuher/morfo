# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

# Morfo.read through the replaceable $stdin. Text on a real pipe is in
# stdin_process_test.rb and tests/shared/io_fixtures.py.
class ReadTest < Minitest::Test
  include StdinSupport

  # --- one token ------------------------------------------------------------

  def test_a_token_is_handed_to_the_block_raw
    with_stdin("hello world\n") do
      assert_equal "hello", Morfo.read { |s| s }
      assert_equal "world", Morfo.read { |s| s }
    end
  end

  def test_the_block_answers_the_value
    with_stdin("42 x\n") do
      assert_equal 42, Morfo.read { |s| Integer(s) }
      assert_equal :x, Morfo.read(&:to_sym)
    end
  end

  def test_any_block_shape_is_a_cast
    with_stdin("7 8 9\n") do
      assert_equal 7, Morfo.read(&->(s) { s.to_i })
      assert_equal 8, Morfo.read(&method(:Integer))
      assert_equal 9.0, Morfo.read(&:to_f)
    end
  end

  def test_the_block_receives_one_string
    with_stdin("abc\n") do
      received = nil
      Morfo.read { |*args| received = args }
      assert_equal ["abc"], received
    end
  end

  # An explicit nil is the default: one value, not an Array.
  def test_a_nil_count_is_the_scalar_form
    with_stdin("5\n") { assert_equal 5, Morfo.read(nil) { |s| s.to_i } }
  end

  # --- n tokens -------------------------------------------------------------

  def test_a_count_reads_that_many_into_an_array
    with_stdin("1 2 3 4\n") do
      assert_equal [1, 2, 3], Morfo.read(3) { |s| s.to_i }
      assert_equal 4, Morfo.read(&:to_i)
    end
  end

  def test_a_count_of_one_is_still_an_array
    with_stdin("1\n") { assert_equal [1], Morfo.read(1, &:to_i) }
  end

  def test_a_count_of_zero_reads_nothing_and_never_calls_the_cast
    with_stdin("1\n") do
      assert_equal([], Morfo.read(0) { flunk "cast called" })
      assert_equal "1", Morfo.read { |s| s }
    end
  end

  def test_the_documented_destructuring_of_several_scalars
    with_stdin("4 5\n") do
      a, b = Morfo.read(2, &:to_i)
      assert_equal [4, 5], [a, b]
    end
  end

  def test_a_count_crosses_lines_and_casts_left_to_right
    with_stdin("a b\n\n  c\td\n") do
      order = []
      got = Morfo.read(4) { |s| order << s; s.upcase }
      assert_equal %w[A B C D], got
      assert_equal %w[a b c d], order
    end
  end

  def test_the_result_is_a_container_to_chain_conversions_on
    with_stdin("1 1 2\n") { assert_equal Set[1, 2], Morfo.read(3, &:to_i).to_set }
  end

  # --- no default cast ------------------------------------------------------

  def test_no_block_is_an_argument_error_and_consumes_nothing
    with_stdin("1 2\n") do
      error = assert_exactly_raises(ArgumentError) { Morfo.read }
      assert_includes error.message, "block"
      assert_exactly_raises(ArgumentError) { Morfo.read(1) }
      assert_equal "1", Morfo.read { |s| s }
    end
  end

  # --- the cast as an argument, as readln takes it -----------------------------

  def test_a_class_is_the_cast_of_one_token
    with_stdin("010 -7 2.5 inf word 3/4\n") do
      assert_equal 10, Morfo.read(Integer)
      assert_equal(-7, Morfo.read(Integer))
      assert_equal 2.5, Morfo.read(Float)
      assert_equal Float::INFINITY, Morfo.read(Float)
      assert_equal "word", Morfo.read(String)
      assert_equal Rational(3, 4), Morfo.read(Rational)
    end
  end

  def test_a_class_is_the_cast_of_a_count
    with_stdin("1 2\n3 4.5\n") do
      assert_equal [1, 2, 3], Morfo.read(3, Integer)
      assert_equal [4.5], Morfo.read(1, Float)
      assert_equal [], Morfo.read(0, Integer)
    end
  end

  def test_a_symbol_or_a_proc_is_the_cast
    with_stdin("1 2 3 4 5\n") do
      assert_equal 1, Morfo.read(:to_i)
      assert_equal [2, 3], Morfo.read(2, :to_i)
      assert_equal 8, Morfo.read(->(s) { s.to_i * 2 })
      assert_equal [10], Morfo.read(1, ->(s) { s.to_i * 2 })
    end
  end

  # The grammar readln(Integer) follows, token by token.
  def test_a_class_refuses_what_readln_refuses
    %w[0x10 1_000 0b11 1.5 abc].each do |token|
      with_stdin("#{token}\n") { assert_exactly_raises(ArgumentError) { Morfo.read(Integer) } }
    end
    with_stdin("1e400\n") { assert_exactly_raises(RangeError) { Morfo.read(Float) } }
    with_stdin("0x1p3\n") { assert_exactly_raises(ArgumentError) { Morfo.read(1, Float) } }
  end

  def test_a_class_that_is_no_cast_is_an_argument_error_and_consumes_nothing
    with_stdin("1 2\n") do
      [Array, Hash, Object, Class.new].each do |bad|
        error = assert_exactly_raises(ArgumentError) { Morfo.read(bad) }
        assert_includes error.message, "Morfo.read"
        assert_includes error.message, "not a supported cast class"
        assert_exactly_raises(ArgumentError) { Morfo.read(1, bad) }
      end
      assert_equal [1, 2], Morfo.read(2, Integer)
    end
  end

  def test_a_count_is_never_taken_for_a_cast
    with_stdin("1 2 3\n") do
      assert_exactly_raises(ArgumentError) { Morfo.read(2) }
      assert_exactly_raises(ArgumentError) { Morfo.read(nil) }
      assert_equal [1, 2], Morfo.read(2.0, Integer)
      assert_equal 3, Morfo.read(nil, Integer)
    end
  end

  # --- errors ---------------------------------------------------------------

  def test_end_of_input_is_an_eof_error_and_the_cast_is_not_called
    ["", "   ", " \n\t\r\n\n"].each do |input|
      with_stdin(input) do
        error = assert_exactly_raises(EOFError) { Morfo.read { flunk "cast called" } }
        assert_includes error.message, "end of input"
      end
    end
  end

  def test_end_of_input_after_the_last_token
    with_stdin("1\n") do
      assert_equal 1, Morfo.read(&:to_i)
      assert_exactly_raises(EOFError) { Morfo.read(&:to_i) }
      assert_exactly_raises(EOFError) { Morfo.read(&:to_i) }
    end
  end

  def test_end_of_input_inside_a_count_is_an_eof_error
    with_stdin("1 2\n") do
      seen = []
      assert_exactly_raises(EOFError) { Morfo.read(3) { |s| seen << s } }
      assert_equal %w[1 2], seen
    end
  end

  def test_what_the_cast_raises_comes_through_unchanged
    custom = Class.new(StandardError)
    with_stdin("abc 1.5 x y\n") do
      assert_exactly_raises(ArgumentError) { Morfo.read { |s| Integer(s) } }
      assert_exactly_raises(ArgumentError) { Morfo.read { |s| Integer(s) } }
      assert_exactly_raises(custom) { Morfo.read { raise custom } }
      assert_exactly_raises(NoMethodError) { Morfo.read(&:no_such_cast) }
    end
  end

  # The doc: "&:to_i turns "x" into 0 and raises nothing".
  def test_a_cast_that_cannot_fail_answers_what_it_answers
    with_stdin("x\n") { assert_equal 0, Morfo.read(&:to_i) }
  end

  def test_a_closed_stream_raises_and_does_not_read_as_a_value
    with_stdin("1\n") do |stream|
      stream.close
      assert_raises(IOError) { Morfo.read { flunk "cast called" } }
    end
  end

  # --- tokens ---------------------------------------------------------------

  def test_every_ascii_whitespace_delimits
    with_stdin(" a\tb\vc\fd\re\nf ") do
      assert_equal %w[a b c d e f], Morfo.read(6) { |s| s }
    end
  end

  # Ruby's \s is ASCII only, the module's "whitespace-delimited": no-break and
  # ideographic spaces belong to the token.
  def test_unicode_spaces_do_not_delimit
    with_stdin("a b c　d é\n") do
      assert_equal ["a b", "c　d", "é"], Morfo.read(3) { |s| s }
    end
  end

  # The cursor walks the line in bytes; multi-byte tokens must not shift it.
  def test_multi_byte_tokens_at_every_offset
    words = ["é", "日本語", "a", "ñandú", "😀😀", "b"]
    line = Array.new(200) { |i| words[i % words.size] }
    with_stdin("#{line.join(" ")}\né z\n") do
      assert_equal line, Morfo.read(line.size) { |s| s }
      assert_equal %w[é z], Morfo.readln { |s| s }
    end
    with_stdin("é a\ré b\n日本 語\n") do
      assert_equal "é", Morfo.read { |s| s }
      assert_equal %w[a é b], Morfo.readln { |s| s }
      assert_equal %w[日本 語], Morfo.readln { |s| s }
    end
  end

  def test_a_token_is_the_callers_to_change
    with_stdin("abc def\n") do
      assert_equal "ABC", Morfo.read { |s| s.upcase!; s }
      assert_equal "def", Morfo.read { |s| s }
    end
  end

  # --- the seam -------------------------------------------------------------

  def test_the_reader_follows_a_replaced_stdin
    with_stdin("1\n") { assert_equal 1, Morfo.read(&:to_i) }
    with_stdin("2\n") { assert_equal 2, Morfo.read(&:to_i) }
  end

  # The comment on the tokenizer: "a swap drops whatever is still buffered".
  def test_swapping_stdin_drops_the_buffered_rest_of_the_line
    first = StringIO.new("1 2\n3\n")
    with_stdin(first) { assert_equal 1, Morfo.read(&:to_i) }
    with_stdin("9\n") { assert_equal 9, Morfo.read(&:to_i) }
    with_stdin(first) { assert_equal 3, Morfo.read(&:to_i) }
  end

  def test_a_stream_needs_only_gets
    with_stdin(LineFeed.new(["5 6\n"])) { assert_equal [5, 6], Morfo.read(2, &:to_i) }
  end

  # A line is pulled only when a token needs it: an eager read would block a
  # program on a terminal until EOF.
  def test_a_line_is_pulled_only_when_needed
    feed = LineFeed.new(["1 2\n", "3\n", "4\n"])
    with_stdin(feed) do
      Morfo.read(&:to_i)
      assert_equal 1, feed.gets_calls
      Morfo.read(&:to_i)
      assert_equal 1, feed.gets_calls
      Morfo.read(&:to_i)
      assert_equal 2, feed.gets_calls
    end
  end

  # A gets that hands out several lines at once, as a stream of the caller's
  # own may: a line still ends at its newline.
  def test_a_gets_that_hands_out_several_lines_is_still_several_lines
    with_stdin(LineFeed.new(["1 2\n3 4\n\n5\n", "6 7\n"])) do
      assert_equal 1, Morfo.read(&:to_i)
      assert_equal [2], Morfo.readln(&:to_i)
      assert_equal [3, 4], Morfo.readln(&:to_i)
      assert_equal [5], Morfo.readln(&:to_i)
      assert_equal [6, 7], Morfo.readln(&:to_i)
      assert_raises(EOFError) { Morfo.read(&:to_i) }
    end
  end

  # A token is taken before its cast is called, in a count as one by one.
  def test_a_cast_that_reads_takes_the_token_after_its_own
    with_stdin("2 10 20 1 30 9\n") do
      nested = Morfo.read(2) { |s| Morfo.read(s.to_i, &:to_i) }
      assert_equal [[10, 20], [30]], nested
      assert_equal 9, Morfo.read(&:to_i)
    end
  end

  def test_after_a_token_the_cast_refuses_the_next_read_takes_the_one_after_it
    ["1 x 3 4\n", "1\nx\n3\n4\n", "1 2\nx 3\n4\n"].each do |input|
      with_stdin(input) do
        assert_raises(ArgumentError) { Morfo.read(4, Integer) }
        assert_equal [3, 4], Morfo.read(2, Integer), input.inspect
      end
    end
  end

  # --- hostile input --------------------------------------------------------

  def test_a_nul_is_part_of_the_token_and_integer_rejects_it
    with_stdin("12\0abc 7\n") do
      assert_equal "12\0abc", Morfo.read { |s| s }
      assert_equal 7, Morfo.read(&:to_i)
    end
    with_stdin("12\0abc\n") { assert_exactly_raises(ArgumentError) { Morfo.read { |s| Integer(s) } } }
  end

  def test_binary_input_comes_back_as_its_bytes
    with_stdin("a\xFF\xFEb 2\n".b) do
      assert_equal "a\xFF\xFEb".b, Morfo.read { |s| s }
      assert_equal 2, Morfo.read(&:to_i)
    end
  end

  # The doc is silent on invalid UTF-8 (docs/open-questions.md asks): only that
  # it is a raised error or the bytes, and never a wrong value or a hang.
  def test_invalid_utf8_is_an_error_or_the_bytes
    with_stdin("\xFF\xFE 5\n") do
      got = begin
        Morfo.read { |s| s }
      rescue StandardError => e
        e
      end
      assert(got.is_a?(StandardError) || got.b == "\xFF\xFE".b, got.inspect)
    end
  end

  def test_a_very_long_token
    token = "a" * 2_000_000
    with_stdin("#{token} tail\n") do
      assert_equal token, Morfo.read { |s| s }
      assert_equal "tail", Morfo.read { |s| s }
    end
  end

  def test_an_enormous_integer_token
    digits = 100_000
    with_stdin("-#{"9" * digits}\n") do
      assert_equal(-(10**digits - 1), Morfo.read { |s| Integer(s) })
    end
  end

  # What a negative count should do is written up in the findings; under any
  # answer it must not eat input.
  def test_a_negative_count_consumes_nothing
    with_stdin("1 2\n") do
      begin
        Morfo.read(-1) { flunk "cast called" }
      rescue ArgumentError
        nil
      end
      assert_equal "1", Morfo.read { |s| s }
    end
  end

  # A count from hostile input: an error of some kind, immediately, not a hang
  # or a process killed for memory. Which kind is written up in the findings.
  def test_enormous_counts_end_in_an_error
    [2**31, 10**12, 2**61, 2**64, 2**70, 10**30].each do |count|
      with_stdin("1 2\n") do
        assert_raises(EOFError, ArgumentError, RangeError, NoMemoryError, "count #{count}") do
          Morfo.read(count) { |s| s }
        end
      end
    end
  end
end
