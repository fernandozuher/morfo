package morfomath

import "cmp"

// MinMax returns the smallest and the largest element of s together, in
// one pass: slices.Min and slices.Max without reading s twice.
//
// Ties keep the first of the equal smallest and the first of the equal
// largest, as MaxSeq and MinSeq do — which can only be told apart for a
// float's two zeroes, where MinMax([]float64{0, math.Copysign(0, -1)})
// gives the +0 it met first for both. A NaN anywhere propagates to both
// results, as slices.Min and slices.Max propagate it.
//
// An empty slice has neither, so it panics, as slices.Max does.
//
// O(n) comparisons, no allocation.
//
// Usage:
//
//	lo, hi := morfomath.MinMax(morfoio.ReadLn[int]())
//	morfoio.Print([]int{hi - lo})
func MinMax[S ~[]E, E cmp.Ordered](s S) (E, E) {
	if len(s) == 0 {
		panic("morfomath.MinMax: empty slice")
	}
	lo, hi := s[0], s[0]
	for _, v := range s[1:] {
		// v != v is true only of a NaN, so it overtakes both and, since
		// nothing is ever less or greater than a NaN, stays there.
		if v < lo || v != v {
			lo = v
		}
		if v > hi || v != v {
			hi = v
		}
	}
	return lo, hi
}
