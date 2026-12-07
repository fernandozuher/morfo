package morfocollections

// Distinct returns the elements of s with every duplicate removed,
// wherever it sits, keeping the first occurrence of each value in s's
// own order: Distinct([]int{1, 2, 1, 1, 3}) is [1 2 3]. s itself is never
// modified, and an empty or nil s gives an empty slice.
//
// The order-preserving counterpart of slices.Compact, which only merges
// neighbours; Java's and C#'s distinct are this one. Go spells it today
// as a map[T]bool written by hand inside slices.DeleteFunc, and sorting
// first answers a different question — the result comes back sorted.
//
// Sameness is ==, through a map, so a NaN is never equal to another NaN
// and every NaN stays.
//
// O(n) expected, one map and one new slice.
//
// Usage:
//
//	morfoio.Print(morfocollections.Distinct(morfoio.ReadLn[int]()))
func Distinct[S ~[]E, E comparable](s S) S {
	seen := make(map[E]struct{}, len(s))
	kept := make(S, 0, len(s))
	for _, v := range s {
		if _, ok := seen[v]; ok {
			continue
		}
		seen[v] = struct{}{}
		kept = append(kept, v)
	}
	return kept
}
