package morfocollections

import (
	"cmp"
	"fmt"
	"math/bits"
	"slices"
)

// NthElement rearranges s in place so that s[k] holds the element a full
// sort would put there, with nothing greater before it and nothing
// smaller after it, and returns that element. The median is
// NthElement(s, len(s)/2).
//
// What C++ spells std::nth_element and Rust select_nth_unstable. Go has
// neither, so the workaround is slices.Sort and an index, O(n log n) for
// an O(n) question.
//
// The two sides are each in no particular order — that is what makes it
// cheaper than a sort — and equal elements keep no relative order. The
// ordering is cmp.Less, slices.Sort's own, so a NaN is placed where a
// sort would place it: first.
//
// It is introselect: quickselect on a median-of-three pivot, falling
// back to slices.Sort of the range still left once it has gone
// 2·log₂(len(s)) levels deep, so a pathological input costs a sort and
// never a quadratic walk. O(n) comparisons on average, O(n log n) at
// worst, no allocation.
//
// k must satisfy 0 <= k < len(s); outside it, NthElement panics, as an
// index out of range does.
//
// Usage:
//
//	arr := morfoio.ReadLn[int]()
//	median := morfocollections.NthElement(arr, len(arr)/2)
func NthElement[S ~[]E, E cmp.Ordered](s S, k int) E {
	if k < 0 || k >= len(s) {
		panic(fmt.Sprintf("morfocollections.NthElement: index %d out of range [0:%d]", k, len(s)))
	}
	return nthElement(s, k, 2*(bits.Len(uint(len(s)))-1))
}

// nthElement is NthElement with its depth budget passed in: the number of
// splits it may still make before it sorts the range left instead.
func nthElement[S ~[]E, E cmp.Ordered](s S, k, depth int) E {
	lo, hi := 0, len(s)
	for ; hi-lo > selectCutoff && depth > 0; depth-- {
		j := partitionAround(s, lo, hi)
		if k <= j {
			hi = j + 1
		} else {
			lo = j + 1
		}
	}
	slices.Sort(s[lo:hi])
	return s[k]
}

// selectCutoff is the length under which a range is sorted outright:
// slices.Sort runs an insertion sort there, cheaper than another split.
const selectCutoff = 16

// partitionAround splits s[lo:hi], which holds at least three elements,
// about the median of its first, middle and last, and returns j such
// that every element of s[lo:j+1] is at most every element of
// s[j+1:hi], neither side empty.
//
// Hoare's scheme, stopping on elements equal to the pivot from both
// ends, so a range of equal values splits down the middle rather than
// peeling off one element a level. Sorting the three candidates first
// leaves s[lo] no greater than the pivot and s[hi-1] no smaller, which
// are the sentinels that keep both scans inside the range.
func partitionAround[S ~[]E, E cmp.Ordered](s S, lo, hi int) int {
	mid := lo + (hi-lo)/2
	if cmp.Less(s[mid], s[lo]) {
		s[mid], s[lo] = s[lo], s[mid]
	}
	if cmp.Less(s[hi-1], s[mid]) {
		s[hi-1], s[mid] = s[mid], s[hi-1]
		if cmp.Less(s[mid], s[lo]) {
			s[mid], s[lo] = s[lo], s[mid]
		}
	}
	pivot := s[mid]
	i, j := lo, hi-1
	for {
		for i++; cmp.Less(s[i], pivot); i++ {
		}
		for j--; cmp.Less(pivot, s[j]); j-- {
		}
		if i >= j {
			return j
		}
		s[i], s[j] = s[j], s[i]
	}
}
