# frozen_string_literal: true

# Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers.
require "morfo"

def quoted(s)
  %("#{s.gsub(/[%",\[\]{}:\x00-\x1f\x7f]/) { format("%%%02X", it.ord) }}")
end

def run(op)
  case op
  when "int", "long" then puts Morfo.read(Integer)
  when "float" then puts "~#{Morfo.read(Float)}"
  when "str" then puts quoted(Morfo.read { it })
  when /\Aints:(\d+)/ then puts "[#{Morfo.read(Regexp.last_match(1).to_i, Integer).join(",")}]"
  when "ln_ints" then puts "[#{Morfo.readln(Integer).join(",")}]"
  when "ln_strs" then puts "[#{Morfo.readln(String).map { quoted(it) }.join(",")}]"
  when "skip" then Morfo.skip_input
  when /\Askip_n:(\d+)/ then Morfo.skip_input(Regexp.last_match(1).to_i)
  when "skip_ln" then Morfo.skip_input_ln
  end
end

begin
  ARGV.each { run(it) }
rescue StandardError
  puts "!"
end
