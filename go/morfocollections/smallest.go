package morfocollections

import (
	"cmp"
	"fmt"
	"slices"
)

// Smallest returns the k smallest elements of s in ascending order:
// Smallest([]int{7, 2, 9, 4, 1}, 3) is [1 2 4]. s itself is never
// modified, and the result is a new slice.
//
// What Python spells heapq.nsmallest, Ruby min(k) and C++
// std::ranges::partial_sort_copy. Go has none of them, so the workaround
// is slices.Sorted and a prefix, O(n log n) where the question needs
// O(n + k log k).
//
// A k of len(s) or more gives every element, sorted — Python's and Ruby's
// answer, not an error — and a k of 0 gives an empty slice. A negative k
// panics. Which of several equal elements at the boundary is kept is
// unspecified, as it must be for any selection; the ordering is cmp.Less,
// so a NaN counts as the smallest of all.
//
// It copies s, runs NthElement on the copy at k, and sorts the first k.
// O(n + k log k) on average, O(n) extra space for the copy.
//
// Usage:
//
//	top3 := morfocollections.Smallest(morfoio.ReadLn[int](), 3)
func Smallest[S ~[]E, E cmp.Ordered](s S, k int) S {
	if k < 0 {
		panic(fmt.Sprintf("morfocollections.Smallest: k = %d is negative", k))
	}
	c := slices.Clone(s)
	if c == nil {
		c = S{}
	}
	if k >= len(c) {
		slices.Sort(c)
		return c
	}
	if k > 0 {
		NthElement(c, k)
	}
	kept := slices.Clone(c[:k])
	slices.Sort(kept)
	return kept
}

// Largest returns the k largest elements of s in descending order:
// Largest([]int{7, 2, 9, 4, 1}, 3) is [9 7 4]. s itself is never
// modified, and the result is a new slice.
//
// The mirror of Smallest, under the same rules: what Python spells
// heapq.nlargest and Ruby max(k); a k of len(s) or more gives every
// element sorted descending, a k of 0 gives an empty slice, a negative k
// panics, and which of several equal elements at the boundary is kept is
// unspecified. The ordering is cmp.Less, so a NaN counts as the smallest
// and is the last to be kept.
//
// O(n + k log k) on average, O(n) extra space for the copy.
//
// Usage:
//
//	podium := morfocollections.Largest(morfoio.ReadLn[int](), 3)
func Largest[S ~[]E, E cmp.Ordered](s S, k int) S {
	if k < 0 {
		panic(fmt.Sprintf("morfocollections.Largest: k = %d is negative", k))
	}
	c := slices.Clone(s)
	if c == nil {
		c = S{}
	}
	if k >= len(c) {
		slices.Sort(c)
		slices.Reverse(c)
		return c
	}
	n := len(c)
	if k > 0 {
		NthElement(c, n-k)
	}
	kept := slices.Clone(c[n-k:])
	slices.Sort(kept)
	slices.Reverse(kept)
	return kept
}
