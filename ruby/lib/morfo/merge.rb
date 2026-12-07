# frozen_string_literal: true

module Morfo
  # Merges +a+ and +b+, each already sorted ascending, into one sorted Array in
  # a single pass, without sorting again.
  #
  #   Morfo.merge([1, 4, 6], [2, 3, 5])   # returns [1, 2, 3, 4, 5, 6]
  #
  # Ruby's fold is <tt>(a + b).sort</tt>: it sorts again what was already
  # sorted, O((n + m) log (n + m)) for a linear job.
  #
  # The merge is stable: of two equal elements the one from +a+ comes first,
  # so <tt>Morfo.merge([1], [1.0])</tt> is <tt>[1, 1.0]</tt>. Elements are ordered by <tt><=></tt>, as Array#sort
  # orders them, and two that cannot be compared raise ArgumentError as sort
  # does -- NaN among them, whose <tt><=></tt> answers nil.
  #
  # Unsorted inputs give an unspecified order, never an error of their own:
  # every element of both still appears exactly once. Neither input is
  # modified, and the result is always a new Array. Anything answering
  # +to_a+ is accepted, a Range or an Enumerator as well as an Array, but
  # not +nil+: a missing Array is not an empty one, and raises TypeError.
  #
  # O(n + m) comparisons, at most n + m - 1, and one new Array of n + m.
  # See docs/modules/collections.md.
  def self.merge(a, b)
    raise TypeError, "Morfo.merge: nil is not a sequence" if a.nil? || b.nil?

    a = a.to_a
    b = b.to_a
    n = a.size
    m = b.size
    return a + b if n.zero? || m.zero?

    # The two heads are kept in locals and each element is appended: under the
    # interpreter the loop's own steps, not the comparison, are what it costs.
    merged = []
    i = 0
    j = 0
    left = a[0]
    right = b[0]
    while true
      if ((right <=> left) || merge_incomparable(right, left)) < 0
        merged << right
        break if (j += 1) == m

        right = b[j]
      else
        merged << left
        break if (i += 1) == n

        left = a[i]
      end
    end
    merged.concat(i < n ? a[i..] : b[j..])
  end

  # ArgumentError for two elements that cannot be compared, in the words
  # Array#sort uses.
  def self.merge_incomparable(a, b)
    raise ArgumentError, "comparison of #{a.class} with #{b.class} failed"
  end
  private_class_method :merge_incomparable
end
