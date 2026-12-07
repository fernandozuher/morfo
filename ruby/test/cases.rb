# frozen_string_literal: true

# Runs a shared case file against a call; the format is in tests/shared/model.py.
module SharedCases
  ROOT = File.expand_path("../../tests/shared/cases", __dir__)

  def self.number(text)
    return Float::NAN if text == "nan"
    return Float::INFINITY if text == "inf"
    return -Float::INFINITY if text == "-inf"

    Float(text)
  end

  def self.inside(field) = field[1...-1]

  def self.split(field)
    inside(field).empty? ? [] : inside(field).split(",", -1)
  end

  def self.unescape(s) = s.gsub(/%([0-9A-F]{2})/) { Regexp.last_match(1).to_i(16).chr }

  class Row
    attr_reader :fields

    def initialize(fields) = @fields = fields
    def field(i) = @fields[3 + i]
    def integer(i) = Integer(field(i))
    def float(i) = SharedCases.number(field(i))
    def ints(i) = SharedCases.split(field(i)).map { Integer(it) }
    def floats(i) = SharedCases.split(field(i)).map { SharedCases.number(it) }
    def str(i) = SharedCases.unescape(SharedCases.inside(field(i)))
    def strs(i) = SharedCases.split(field(i)).map { SharedCases.unescape(SharedCases.inside(it)) }
    def nints(i) = SharedCases.split(field(i)).map { it == "null" ? nil : Integer(it) }
  end

  def self.escape(s)
    %("#{s.gsub(/[%",\[\]{}:\x00-\x1f\x7f]/) { format("%%%02X", it.ord) }}")
  end

  def self.render(v)
    case v
    when nil then "null"
    when true, false then v.to_s
    when Integer then v.to_s
    when Float then "~#{v}"
    when String then escape(v)
    when Hash then "{#{v.keys.sort.map { "#{render(it)}:#{render(v[it])}" }.join(",")}}"
    when Array then "[#{v.map { render(it) }.join(",")}]"
    else raise TypeError, "no canonical text for #{v.inspect}"
    end
  end

  def self.tokens(s) = s.delete_prefix("~").split(/[\[\],]/).reject(&:empty?)

  def self.equal_numbers(a, b)
    x = number(a)
    y = number(b)
    return x.nan? && y.nan? if x.nan? || y.nan?

    x == y && (1.0 / x).positive? == (1.0 / y).positive?
  end

  def self.matches?(actual, expected)
    return actual == expected unless actual.include?("~") || expected.include?("~")

    a = tokens(actual)
    b = tokens(expected)
    a.size == b.size && a.zip(b).all? { |x, y| equal_numbers(x, y) }
  end

  def self.run(test, name)
    failures = []
    File.foreach(File.join(ROOT, "#{name}.txt"), encoding: "utf-8") do |line|
      line = line.chomp
      next if line.empty? || line.start_with?("#")

      fields = line.split("\t", -1)
      next unless fields[1] == "*" || fields[1].split(",").include?("rb")

      expected = fields[-1]
      begin
        actual = yield Row.new(fields)
      rescue StandardError => e
        actual = expected == "!" ? "!" : "! #{e.class}: #{e.message}"
      end
      failures << "case #{fields[0]} concern \"#{fields[2]}\": expected #{expected}, got #{actual}" unless matches?(actual, expected)
    end
    test.assert_empty failures.first(20)
  end
end
