# frozen_string_literal: true

module Morfo
  # The grammar of a numeric token, the same in every port whose reader names
  # the type (docs/modules/io-input.md). Kernel#Integer and Kernel#Float read
  # Ruby's literals instead: "010" is 8 and "08" an error, "0x1F", "0b11",
  # "0d10", "1_000" and "0x1p3" are numbers, "inf" and "nan" are not, and
  # "1e400" is Infinity.
  INTEGER_TOKEN = /\A[+-]?[0-9]+\z/
  DECIMAL_TOKEN = /\A[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?\z/
  INFINITY_TOKEN = /\A[+-]?inf(?:inity)?\z/i
  NAN_TOKEN = /\A[+-]?nan\z/i
  private_constant :INTEGER_TOKEN, :DECIMAL_TOKEN, :INFINITY_TOKEN, :NAN_TOKEN

  # A lambda each, so that nothing stands between +map+ and the match: it runs
  # once per token.
  INTEGER_CAST = lambda do |token|
    raise ArgumentError, "morfo: cannot parse #{token.inspect} as Integer" unless INTEGER_TOKEN.match?(token)

    # Nothing but a sign and decimal digits, so to_i reads all of it.
    token.to_i
  end

  FLOAT_CAST = lambda do |token|
    if DECIMAL_TOKEN.match?(token)
      # Likewise to_f. Under -w Ruby itself warns of a number past either end
      # of the range.
      value = token.to_f
      raise RangeError, "morfo: #{token.inspect} is out of range for Float" if value.infinite?

      value
    elsif INFINITY_TOKEN.match?(token)
      token.start_with?("-") ? -Float::INFINITY : Float::INFINITY
    elsif NAN_TOKEN.match?(token)
      Float::NAN
    else
      raise ArgumentError, "morfo: cannot parse #{token.inspect} as Float"
    end
  end
  private_constant :INTEGER_CAST, :FLOAT_CAST

  # The conversion classes read and readln accept. Integer and Float follow
  # the grammar above; the other three are their Kernel conversions, which
  # have no counterpart in the other ports. A closed list: any other class
  # is refused by name, where Kernel.public_send(cast.name) would call
  # whatever Kernel method a caller's class happened to be named after.
  CLASS_CASTS = {
    Integer => INTEGER_CAST,
    Float => FLOAT_CAST,
    Rational => ->(token) { Rational(token) },
    Complex => ->(token) { Complex(token) },
    String => ->(token) { String(token) }
  }.freeze
  private_constant :CLASS_CASTS

  # What +read+ and +readln+ call with each token: the block, or the argument
  # given in its place, which is one of the classes above or anything
  # answering +to_proc+ (a Symbol, a Proc, a Method).
  def self.token_cast(cast, block, reader)
    cast ||= block
    raise ArgumentError, "Morfo.#{reader}: a cast (block, Symbol, or Class) is required" unless cast
    return cast.to_proc unless cast.is_a?(Class)

    CLASS_CASTS.fetch(cast) do
      raise ArgumentError, "Morfo.#{reader}: #{cast} is not a supported cast class " \
                           "(#{CLASS_CASTS.keys.join(', ')}) — pass a block instead"
    end
  end
  private_class_method :token_cast
end
