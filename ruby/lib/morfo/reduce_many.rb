# frozen_string_literal: true

module Morfo
  # Runs every fold over +values+ in one pass, returning their results
  # positionally. Folds are given as alternating operation and seed
  # arguments, where each operation is a Symbol, as to +inject+, or anything
  # responding to +call+:
  #
  #   total, biggest, joined = Morfo.reduce_many(
  #     Morfo.readln(&:to_i),
  #     :+, 0,
  #     ->(a, v) { [a, v].max }, -Float::INFINITY,
  #     ->(a, v) { a + v.to_s }, ""
  #   )
  #
  # Consumes +values+ once, so it works on a lazy Enumerator. Empty input
  # returns the seeds. An argument that is no operation raises TypeError
  # before anything is read. See docs/modules/collections.md.
  def self.reduce_many(values, *folds)
    unless folds.size.even?
      raise ArgumentError, "Morfo.reduce_many: expected alternating operation and seed arguments"
    end

    operations = folds.each_slice(2).map do |operation, _seed|
      next operation if operation.respond_to?(:call)
      next operation.to_proc if operation.respond_to?(:to_proc)

      raise TypeError, "Morfo.reduce_many: #{operation.inspect} is not an operation " \
                       "(a Symbol, or anything responding to call)"
    end
    accumulators = folds.each_slice(2).map(&:last)

    values.each do |value|
      operations.each_with_index do |operation, i|
        accumulators[i] = operation.call(accumulators[i], value)
      end
    end

    accumulators
  end
end
