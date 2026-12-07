# frozen_string_literal: true

module Morfo
  # Rearranges +values+ in place so that position +k+ holds the element a full
  # sort would put there, with nothing greater before it and nothing smaller
  # after it, and returns that element.
  #
  #   arr = [7, 2, 9, 4, 1]
  #   Morfo.nth_element(arr, 2)   # returns 4
  #   arr[2]                      # 4, with 1 and 2 before it and 7 and 9 after
  #
  # The median is <tt>Morfo.nth_element(values, values.size / 2)</tt>. Each
  # side is left in no particular order, which is what makes it cheaper than a
  # sort, and equal elements keep no order of their own.
  #
  # Ruby's fold is <tt>values.sort![k]</tt> or <tt>values.sort[k]</tt>:
  # O(n log n) for an O(n) question. <tt>min(k + 1).last</tt> is O(n log k)
  # and builds an array.
  #
  # +k+ must satisfy <tt>0 <= k < values.size</tt>. A negative +k+ is not
  # counted from the end, as an Array index would be: it raises IndexError like
  # one past the end, before the array is touched. A non-Integer +k+ raises
  # TypeError.
  #
  # Elements are ordered by <tt><=></tt>, as Array#sort orders them, and two
  # that cannot be compared raise ArgumentError as sort does -- NaN among
  # them, whose <tt><=></tt> answers nil.
  #
  # Introselect: quickselect with a median-of-three pivot, falling back to
  # sorting the remaining range once the loop has narrowed 2 log2 n times
  # without finishing. O(n) comparisons on average, O(n log n) at worst; O(1)
  # extra space, bar the sort of a range, which copies it.
  #
  # Array#sort compares Integers, Floats and Strings itself, with no method
  # call, and a loop in Ruby is no match for it on a short range: a range of
  # those under the length nth_sort_below gives is sorted, the whole array
  # with <tt>sort!</tt>. Past it, a numeric pivot compares with its own
  # <tt><</tt> and <tt>></tt>, which the interpreter runs without a call.
  # See docs/modules/collections.md.
  def self.nth_element(values, k)
    unless k.is_a?(Integer)
      raise TypeError, "Morfo.nth_element: k must be an Integer, got #{k.class}"
    end

    n = values.size
    unless k >= 0 && k < n
      raise IndexError,
            "Morfo.nth_element: k = #{k} is out of range for an array of #{n}"
    end

    lo = 0
    hi = n - 1
    depth = 2 * (n.bit_length - 1)
    while lo < hi
      if depth.zero? || hi - lo < nth_sort_below(values[lo])
        if hi - lo == n - 1
          values.sort!
        else
          values[lo..hi] = values[lo..hi].sort
        end
        break
      end
      depth -= 1

      mid = (lo + hi) / 2
      values[lo], values[mid] = values[mid], values[lo] if nth_less(values[mid], values[lo])
      values[lo], values[hi] = values[hi], values[lo] if nth_less(values[hi], values[lo])
      values[mid], values[hi] = values[hi], values[mid] if nth_less(values[hi], values[mid])
      pivot = values[mid]

      # Hoare's partition: afterwards everything in lo..j is <= pivot,
      # everything in i..hi is >= pivot, and whatever lies between equals it
      # and is already where a sort would put it.
      if pivot.is_a?(Integer) || pivot.is_a?(Float)
        i = nth_split_numbers(values, lo, hi, pivot)
        j = i - 1
      else
        # The bounds keep an inconsistent <=> from running off the range.
        i = lo
        j = hi
        while i <= j
          i += 1 while i <= hi && ((pivot <=> (left = values[i])) || nth_incomparable(pivot, left)) > 0
          j -= 1 while j >= lo && ((pivot <=> (right = values[j])) || nth_incomparable(pivot, right)) < 0
          next unless i <= j

          values[i] = right
          values[j] = left
          i += 1
          j -= 1
        end
      end

      if k <= j
        hi = j
      elsif k >= i
        lo = i
      else
        break
      end
    end
    values[k]
  end

  # Hoare's partition of <tt>values[lo..hi]</tt> around a numeric +pivot+
  # that is in it: returns the index from which every element is >= pivot,
  # everything before it being <= pivot.
  #
  # Integer and Float answer < and > as their <=> does, whatever the other
  # operand, but for one case: against a NaN both are false, where <=> is nil.
  # Each scan stops on such an element, and there it is asked the other way.
  # The pivot stops both scans inside the range. A method of its own, so that
  # YJIT compiles the loop.
  def self.nth_split_numbers(values, lo, hi, pivot)
    i = lo
    j = hi
    while i <= j
      i += 1 while pivot > (left = values[i])
      nth_incomparable(pivot, left) unless pivot <= left
      j -= 1 while pivot < (right = values[j])
      nth_incomparable(pivot, right) unless pivot >= right
      next unless i <= j

      values[i] = right
      values[j] = left
      i += 1
      j -= 1
    end
    i
  end
  private_class_method :nth_split_numbers

  # The length under which sorting a range of elements like +sample+ is faster
  # than selecting in it: measured under the interpreter, where it is longest.
  def self.nth_sort_below(sample)
    case sample
    when Integer then 16_384
    when String then 4_096
    when Float then 1_024
    else 0
    end
  end
  private_class_method :nth_sort_below

  # +a+ sorts before +b+ by <tt><=></tt>.
  def self.nth_less(a, b)
    ((a <=> b) || nth_incomparable(a, b)).negative?
  end
  private_class_method :nth_less

  # ArgumentError for two elements that cannot be compared, in the words
  # Array#sort uses.
  def self.nth_incomparable(a, b)
    raise ArgumentError, "comparison of #{a.class} with #{b.class} failed"
  end
  private_class_method :nth_incomparable
end
