# frozen_string_literal: true

# Helpers for the tests that read standard input through Ruby's replaceable $stdin.
# Not itself a test file: the runner's glob takes only *_test.rb.
require "stringio"
require_relative "../lib/morfo"

module StdinSupport
  # A $stdin that hands out +lines+ one gets at a time and counts the asking, the
  # least a stream has to be for morfo's readers.
  class LineFeed
    attr_reader :gets_calls

    def initialize(lines)
      @lines = lines.dup
      @gets_calls = 0
    end

    def gets
      @gets_calls += 1
      @lines.shift
    end
  end

  # Runs the block with $stdin reading +input+ (a String, or a stream as it is)
  # and puts the real $stdin back afterwards.
  def with_stdin(input)
    saved = $stdin
    $stdin = input.is_a?(String) ? StringIO.new(input) : input
    yield $stdin
  ensure
    $stdin = saved
  end

  # assert_raises also accepts a subclass; a contract that names the class wants
  # that class exactly.
  def assert_exactly_raises(klass, &block)
    error = assert_raises(klass, &block)
    assert_instance_of klass, error
    error
  end

  def read_all_tokens
    tokens = []
    loop { tokens << Morfo.read { |s| s } }
  rescue EOFError
    tokens
  end
end
