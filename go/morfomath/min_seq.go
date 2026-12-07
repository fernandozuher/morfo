package morfomath

import (
	"cmp"
	"iter"
)

// MinSeq returns the smallest value seq yields — slices.Min for a lazy
// sequence, so a map's values fold without being collected into a slice
// first. Same semantics as slices.Min: cmp.Ordered elements, ties keep
// the first seen, and for floats a NaN anywhere propagates (each step is
// the min builtin).
//
// An empty sequence has no minimum, so it panics, as slices.Min does.
//
// Usage:
//
//	rarest := morfomath.MinSeq(maps.Values(morfocollections.Counter(arr)))
func MinSeq[T cmp.Ordered](seq iter.Seq[T]) T {
	var acc T
	first := true
	for v := range seq {
		if first {
			acc = v
			first = false
			continue
		}
		acc = min(acc, v)
	}
	if first {
		panic("morfomath.MinSeq: empty sequence")
	}
	return acc
}
