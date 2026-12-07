# frozen_string_literal: true

module Morfo
  # Determines if a value is falsy by morfo's definition.
  # Falsy: false, 0, empty string, empty collections, and nil.
  def self.falsy?(v)
    # Not v == false: that asks the value, and an == written for its own class
    # answers true for anything, or raises on reading a field of false.
    return true if v.nil? || false.equal?(v)
    return true if v.is_a?(Numeric) && v.zero?
    # Anything that answers empty?: a String, an Array, a Hash, a Set, and a
    # class of the caller's own that defines it.
    return v.empty? if v.respond_to?(:empty?)

    false
  end
  private_class_method :falsy?

  # Returns the first truthy argument, where falsy is: false, 0, empty string,
  # empty collections, and nil.
  #
  #   Morfo.or_if_falsy(0, 10)              # returns 10
  #   Morfo.or_if_falsy("", "default")      # returns "default"
  #   Morfo.or_if_falsy(false, true)        # returns true
  #   Morfo.or_if_falsy([], [1, 2])         # returns [1, 2]
  #   Morfo.or_if_falsy                     # returns nil
  def self.or_if_falsy(*values)
    values.each do |v|
      return v unless falsy?(v)
    end
    # The last argument, not nil: two falsy values need not be equal —
    # distinct empty collections are all falsy — so the caller's own last
    # value is the meaningful answer. values[-1] is already nil when there
    # are no arguments.
    values[-1]
  end
end
