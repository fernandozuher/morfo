package morfomath

import (
	"cmp"
	"iter"
)

// MaxSeq returns the largest value seq yields — slices.Max for a lazy
// sequence, so a map's values fold without being collected into a slice
// first. Same semantics as slices.Max: cmp.Ordered elements, ties keep
// the first seen, and for floats a NaN anywhere propagates (each step is
// the max builtin).
//
// An empty sequence has no maximum, so it panics, as slices.Max does.
//
// Usage:
//
//	commonest := morfomath.MaxSeq(maps.Values(morfocollections.Counter(arr)))
func MaxSeq[T cmp.Ordered](seq iter.Seq[T]) T {
	var acc T
	first := true
	for v := range seq {
		if first {
			acc = v
			first = false
			continue
		}
		acc = max(acc, v)
	}
	if first {
		panic("morfomath.MaxSeq: empty sequence")
	}
	return acc
}
