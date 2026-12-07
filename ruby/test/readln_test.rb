# frozen_string_literal: true

require "minitest/autorun"
require_relative "support"

class ReadlnTest < Minitest::Test
  include StdinSupport

  # --- the three spellings of the cast -------------------------------------

  def test_a_block_is_a_cast
    with_stdin("foo bar\n1 2\n") do
      assert_equal %w[foo bar], Morfo.readln { |s| s }
      assert_equal [1, 2], Morfo.readln { |s| s.to_i }
    end
  end

  def test_a_symbol_is_a_cast_as_a_block_and_as_an_argument
    with_stdin("1 2\n3 4\n") do
      assert_equal [1, 2], Morfo.readln(&:to_i)
      assert_equal [3, 4], Morfo.readln(:to_i)
    end
  end

  def test_anything_with_to_proc_is_a_cast
    with_stdin("1 2\n3 4\n") do
      assert_equal [2, 4], Morfo.readln(->(s) { s.to_i * 2 })
      assert_equal [3, 4], Morfo.readln(method(:Integer))
    end
  end

  # --- each conversion class -----------------------------------------------

  # Integer and Float name a type, and follow the grammar of a numeric token
  # that every port's typed reader follows (docs/modules/io-input.md), not
  # Ruby's literal rules: Kernel#Integer reads "010" as 8 and refuses "08".

  def refused(klass, tokens, error = ArgumentError)
    tokens.each do |token|
      with_stdin("1 #{token} 3\n") do
        raised = assert_raises(error, "#{klass} read #{token.inspect}") { Morfo.readln(klass) }
        assert_instance_of error, raised
        assert_includes raised.message, token.inspect
      end
    end
  end

  def test_integer
    with_stdin("-7 0 +5 010 08 017 -0\n") do
      assert_equal [-7, 0, 5, 10, 8, 17, 0], Morfo.readln(Integer)
    end
  end

  def test_an_integer_token_is_a_sign_and_ascii_decimal_digits
    refused(Integer, %W[0x1F 0b11 0o17 0d10 1_000 1e3 5.0 12abc + - ++5 5- \u0663 \uff11\uff12])
  end

  def test_float
    with_stdin("1.5 -2e3 7 .5 5. 5.e3 1E-2 +1.5e+2 010 -0\n") do
      got = Morfo.readln(Float)
      assert_equal [1.5, -2000.0, 7.0, 0.5, 5.0, 5000.0, 0.01, 150.0, 10.0, -0.0], got
      assert(got.all?(Float), got.inspect)
      assert_equal(-Float::INFINITY, 1 / got.last)
    end
  end

  def test_a_float_token_is_decimal
    refused(Float, %W[0x10 0x1p3 1p3 1_000.5 1_0 1.5f 1d 1e 1e+ . e5 + ++1 1.5.2 1,5 \u0663.5])
  end

  def test_inf_infinity_and_nan_in_any_case_with_a_sign
    with_stdin("inf +INF Infinity iNfInItY -inf -INFINITY\nnan NaN -nan +NAN\n") do
      infinity = Float::INFINITY
      assert_equal [infinity, infinity, infinity, infinity, -infinity, -infinity], Morfo.readln(Float)
      got = Morfo.readln(Float)
      assert_equal 4, got.size
      assert(got.all? { it.is_a?(Float) && it.nan? }, got.inspect)
    end
    refused(Float, %w[infinit in nan(abc) nan() nanx infinityy +-inf])
  end

  def test_a_float_past_the_largest_is_out_of_range_and_one_under_the_smallest_rounds
    refused(Float, %w[1e400 -1e400 1.7976931348623159e308] + ["9" * 400], RangeError)
    with_stdin("1.7976931348623157e308 1.7976931348623158e308 5e-324 1e-400 -1e-400\n") do
      got = Morfo.readln(Float)
      assert_equal [Float::MAX, Float::MAX, 5e-324, 0.0, -0.0], got
      assert_equal(-Float::INFINITY, 1 / got.last)
    end
  end

  def test_rational
    with_stdin("3/4 2 0.5\n") do
      got = Morfo.readln(Rational)
      assert_equal [3r / 4, 2r, 1r / 2], got
      assert(got.all?(Rational), got.inspect)
    end
  end

  def test_complex
    with_stdin("1+2i 3 -i\n") do
      got = Morfo.readln(Complex)
      assert_equal [Complex(1, 2), Complex(3, 0), Complex(0, -1)], got
      assert(got.all?(Complex), got.inspect)
    end
  end

  def test_string
    with_stdin("a é\n") { assert_equal %w[a é], Morfo.readln(String) }
  end

  # --- errors --------------------------------------------------------------

  def test_no_cast_is_an_argument_error_and_consumes_nothing
    with_stdin("1 2\n") do
      error = assert_exactly_raises(ArgumentError) { Morfo.readln }
      assert_includes error.message, "cast"
      assert_exactly_raises(ArgumentError) { Morfo.readln(nil) }
      assert_equal %w[1 2], Morfo.readln { |s| s }
    end
  end

  def test_an_unsupported_class_is_an_argument_error_naming_the_choices
    [Array, Hash, Symbol, Object, Class, Class.new, Class.new(String)].each do |bad|
      with_stdin("1 2\n") do
        error = assert_exactly_raises(ArgumentError) { Morfo.readln(bad) }
        assert_includes error.message, "not a supported cast class", bad.inspect
        %w[Integer Float Rational Complex String].each { assert_includes error.message, it }
        assert_equal %w[1 2], Morfo.readln { |s| s }, "the line must not be consumed"
      end
    end
  end

  def test_something_with_no_to_proc_raises_and_consumes_nothing
    [42, "to_i", [], Comparable].each do |bad|
      with_stdin("1 2\n") do
        assert_raises(NoMethodError, ArgumentError, TypeError) { Morfo.readln(bad) }
        assert_equal %w[1 2], Morfo.readln { |s| s }
      end
    end
  end

  def test_the_class_table_is_private
    assert_raises(NameError) { Morfo::CLASS_CASTS }
  end

  def test_end_of_input_is_an_eof_error
    ["", "  ", "\n\r\n\t\n"].each do |input|
      with_stdin(input) do
        error = assert_exactly_raises(EOFError) { Morfo.readln { flunk "cast called" } }
        assert_includes error.message, "end of input"
      end
    end
  end

  def test_each_class_raises_what_its_conversion_raises
    { Integer => "x", Float => "x", Rational => "x", Complex => "x" }.each do |klass, bad|
      with_stdin("#{bad}\n") { assert_exactly_raises(ArgumentError) { Morfo.readln(klass) } }
    end
    with_stdin("1.5\n") { assert_exactly_raises(ArgumentError) { Morfo.readln(Integer) } }
    with_stdin("1/0\n") { assert_exactly_raises(ZeroDivisionError) { Morfo.readln(Rational) } }
    with_stdin("1.5f\n") { assert_exactly_raises(ArgumentError) { Morfo.readln(Float) } }
  end

  def test_a_block_cast_raises_through
    custom = Class.new(StandardError)
    with_stdin("1 2\n") { assert_exactly_raises(custom) { Morfo.readln { raise custom } } }
    with_stdin("1 2\n") { assert_exactly_raises(NoMethodError) { Morfo.readln(:no_such_cast) } }
  end

  # --- what a line is ------------------------------------------------------

  def test_it_is_always_an_array
    with_stdin("1\n") { assert_instance_of Array, Morfo.readln(&:to_i) }
  end

  def test_the_array_chains_conversions
    with_stdin("1 1 2\n") { assert_equal Set[1, 2], Morfo.readln { |s| s.to_i }.to_set }
  end

  def test_the_token_order_is_kept_and_each_is_cast_once
    with_stdin("c a b\n") do
      seen = []
      assert_equal %w[C A B], Morfo.readln { |s| seen << s; s.upcase }
      assert_equal %w[c a b], seen
    end
  end

  def test_blank_lines_before_are_skipped
    with_stdin("\n\r\n \t\n1 2\n") { assert_equal [1, 2], Morfo.readln(&:to_i) }
  end

  def test_it_takes_what_a_previous_read_left_on_the_line
    with_stdin("1 2 3\n4\n") do
      assert_equal 1, Morfo.read(&:to_i)
      assert_equal [2, 3], Morfo.readln(&:to_i)
      assert_equal [4], Morfo.readln(&:to_i)
    end
  end

  # The doc: a line reader skips leading whitespace, the newline after a token
  # included, so no port can read the blank remainder of a line.
  def test_a_token_that_ended_a_line_leaves_nothing_to_read_there
    with_stdin("1\n2 3\n") do
      assert_equal 1, Morfo.read(&:to_i)
      assert_equal [2, 3], Morfo.readln(&:to_i)
    end
  end

  def test_no_final_newline_and_crlf
    with_stdin("1 2") { assert_equal [1, 2], Morfo.readln(&:to_i) }
    with_stdin("1 2\r\n3 4\r\n") do
      assert_equal [[1, 2], [3, 4]], [Morfo.readln(&:to_i), Morfo.readln(&:to_i)]
    end
    with_stdin("1 2\r") { assert_equal %w[1 2], Morfo.readln { |s| s } }
  end

  def test_every_ascii_whitespace_splits_but_only_a_newline_ends_it
    with_stdin(" a\tb\vc\fd\re \nf\n") do
      assert_equal %w[a b c d e], Morfo.readln { |s| s }
      assert_equal %w[f], Morfo.readln { |s| s }
    end
  end

  def test_unicode_spaces_do_not_split
    with_stdin("a b c　d é\n") do
      assert_equal ["a b", "c　d", "é"], Morfo.readln { |s| s }
    end
  end

  def test_a_line_is_pulled_only_when_needed
    feed = LineFeed.new(["1 2\n", "3\n"])
    with_stdin(feed) do
      Morfo.readln(&:to_i)
      assert_equal 1, feed.gets_calls
      Morfo.readln(&:to_i)
      assert_equal 2, feed.gets_calls
    end
  end

  # --- hostile input -------------------------------------------------------

  def test_a_nul_stays_in_its_token
    with_stdin("a\0b c\n") { assert_equal ["a\0b", "c"], Morfo.readln { |s| s } }
    with_stdin("1\0002\n") { assert_exactly_raises(ArgumentError) { Morfo.readln(Integer) } }
  end

  def test_binary_input_comes_back_as_its_bytes
    with_stdin("a\xFFb 2\n".b) { assert_equal ["a\xFFb".b, "2".b], Morfo.readln { |s| s } }
  end

  def test_invalid_utf8_is_an_error_or_the_bytes
    with_stdin("\xFF 5\n") do
      got = begin
        Morfo.readln { |s| s }
      rescue StandardError => e
        e
      end
      assert(got.is_a?(StandardError) || got.first.b == "\xFF".b, got.inspect)
    end
  end

  def test_a_very_long_line
    n = 300_000
    with_stdin("#{Array.new(n) { |i| i % 10 }.join(" ")}\n9\n") do
      got = Morfo.readln(&:to_i)
      assert_equal n, got.size
      assert_equal Array.new(n) { |i| i % 10 }, got
      assert_equal 9, Morfo.read(&:to_i)
    end
  end

  def test_enormous_integers_on_a_line
    with_stdin("#{"9" * 20_000} -#{10**25}\n") do
      assert_equal [10**20_000 - 1, -(10**25)], Morfo.readln(Integer)
    end
  end

  # --- read, readln and the skips against a small model -------------------

  # A character-at-a-time model written from the module doc: one cursor, tokens
  # split on ASCII whitespace, a line reader that skips whitespace first.
  class Model
    SPACE = " \t\v\f\r\n"

    def initialize(text)
      @chars = text.chars
      @at = 0
    end

    def skip_space
      @at += 1 while @at < @chars.size && SPACE.include?(@chars[@at])
      raise EOFError if @at == @chars.size
    end

    def token
      skip_space
      from = @at
      @at += 1 while @at < @chars.size && !SPACE.include?(@chars[@at])
      @chars[from...@at].join
    end

    def line
      skip_space
      words = []
      word = +""
      while @at < @chars.size && @chars[@at] != "\n"
        if SPACE.include?(@chars[@at])
          words << word unless word.empty?
          word = +""
        else
          word << @chars[@at]
        end
        @at += 1
      end
      @at += 1 if @at < @chars.size
      words << word unless word.empty?
      words
    end
  end

  def apply_model(model, op)
    case op
    when :token then model.token
    when :line then model.line
    when :skip then model.token && :skipped
    when :skip_ln then model.line && :skipped
    end
  end

  def apply_morfo(op)
    case op
    when :token then Morfo.read { |s| s }
    when :line then Morfo.readln { |s| s }
    when :skip then Morfo.skip_input.nil? && :skipped
    when :skip_ln then Morfo.skip_input_ln.nil? && :skipped
    end
  end

  def outcome
    yield
  rescue EOFError
    :eof
  end

  def check_against_model(text, ops)
    model = Model.new(text)
    with_stdin(text) do
      ops.each_with_index do |op, i|
        want = outcome { apply_model(model, op) }
        got = outcome { apply_morfo(op) }
        assert_equal want, got, "input #{text.inspect}, ops #{ops.inspect}, step #{i}"
      end
    end
  end

  OPS = %i[token line skip skip_ln].freeze
  ALPHABET = ["a", "b", " ", "\n", "\r", "\t"].freeze

  # Every input of up to four characters, under every sequence of three reads.
  def test_every_short_input_under_every_sequence_of_reads
    sequences = OPS.repeated_permutation(3).to_a
    (0..4).each do |length|
      ALPHABET.repeated_permutation(length).each do |chars|
        text = chars.join
        sequences.each { |ops| check_against_model(text, ops) }
      end
    end
  end

  def test_long_random_inputs_against_the_model
    seed = 20_261_115
    rng = Random.new(seed)
    alphabet = ALPHABET + ["ab", "\r\n", "\n\n", "  ", "\v", "\f"]
    1_500.times do
      text = Array.new(rng.rand(0..40)) { alphabet.sample(random: rng) }.join
      ops = Array.new(rng.rand(1..25)) { OPS.sample(random: rng) }
      check_against_model(text, ops)
    end
  end
end
