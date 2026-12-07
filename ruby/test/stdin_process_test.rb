# frozen_string_literal: true

require "minitest/autorun"
require "open3"
require "rbconfig"
require "timeout"
require_relative "support"

# What the $stdin seam does not reach: a real pipe, the external encoding the
# stream hands out, and what an uncaught error does to the process.
class StdinProcessTest < Minitest::Test
  LIB = File.expand_path("../lib", __dir__)

  # A hang here is what would be wrong, so the bound is only a guard against it.
  HANG_GUARD_SECONDS = 60

  def ruby_args(script, encoding)
    [RbConfig.ruby, "--disable-gems", "-E", encoding, "-I", LIB, "-e", %(require "morfo"; #{script})]
  end

  def run_ruby(script, stdin, encoding: "UTF-8")
    out, err, status = Open3.capture3(*ruby_args(script, encoding), stdin_data: stdin, binmode: true)
    [out, err, status]
  end

  def test_all_the_readers_over_a_real_pipe
    script = <<~'RUBY'
      p Morfo.read(&:to_i)
      p Morfo.read(2) { |s| Float(s) }
      p Morfo.readln(Integer)
      Morfo.skip_input
      Morfo.skip_input_ln
      p Morfo.readln { |s| s.upcase }
    RUBY
    out, err, status = run_ruby(script, "7\n1.5 2\n3 4\n9 8 7\n\na b\n")
    assert status.success?, err
    assert_equal "7\n[1.5, 2.0]\n[3, 4]\n[\"A\", \"B\"]\n", out
  end

  def test_uncaught_end_of_input_fails_the_process_naming_the_error
    _, err, status = run_ruby("Morfo.read(&:to_i)", "")
    refute status.success?
    assert_includes err, "EOFError"
    refute_nil status.exitstatus, "a raised error, not a signal"
  end

  def test_a_cast_that_raises_fails_the_process_naming_its_error
    _, err, status = run_ruby("Morfo.readln(Integer)", "1 x\n")
    refute status.success?
    assert_includes err, "ArgumentError"
  end

  # Real stdin hands out the external encoding; a UTF-8 process reads UTF-8 text.
  def test_utf8_text_in_a_utf8_process
    script = "t = Morfo.read { |s| s }; puts t.encoding, t.length, t.bytes.size"
    out, err, status = run_ruby(script, "héllo 1\n")
    assert status.success?, err
    assert_equal "UTF-8\n5\n6\n", out
  end

  def test_binary_external_encoding_hands_back_the_bytes
    script = %q(t = Morfo.read { |s| s }; puts t.unpack1("H*"); puts Morfo.read { |s| s })
    out, err, status = run_ruby(script, "\xFF\xFE 5\n".b, encoding: "ASCII-8BIT")
    assert status.success?, err
    assert_equal "fffe\n5\n", out
  end

  # A prompt-and-answer program: if the reader waited for EOF, this would hang
  # while stdin is still open.
  def test_a_read_returns_before_the_end_of_input
    Open3.popen2(*ruby_args('$stdout.sync = true; puts Morfo.read(&:to_i) * 2; puts Morfo.read(&:to_i) + 1', "UTF-8")) do |stdin, stdout, _|
      stdin.sync = true
      Timeout.timeout(HANG_GUARD_SECONDS) do
        stdin.puts "21"
        assert_equal "42\n", stdout.gets
        stdin.puts "9"
        assert_equal "10\n", stdout.gets
      end
    end
  end
end
