package morfomath

import "iter"

// SumSeq adds every value seq yields — Sum for a lazy sequence, so a
// map's values sum without being collected into a slice first. An empty
// sequence sums to zero.
//
// Same contract as Sum: the result is T, not a widened type, and floats
// are summed exactly.
//
// Usage:
//
//	pairs := morfomath.SumSeq(maps.Values(morfocollections.Counter(socks)))
func SumSeq[T Number](seq iter.Seq[T]) T {
	if isFloat[T]() {
		var exact exactSum
		for v := range seq {
			exact.add(float64(v))
		}
		return exactResult[T](&exact)
	}
	var total T
	for v := range seq {
		total += v
	}
	return total
}
