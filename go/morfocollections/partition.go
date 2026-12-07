package morfocollections

// Partition returns the elements of vs satisfying pred and the rest,
// each group keeping vs's own order. An empty or nil vs gives two empty
// groups, and vs itself is never modified.
//
// The two halves of a filter, in the shape Ruby's Array#partition and
// Rust's Iterator::partition hand back. Go has neither, and no filter
// either: the fold is two passes with the predicate written twice, once
// negated.
//
// Stable in both groups and one pass, so pred is called exactly once per
// element — which matters when it is expensive or has an effect.
//
// One allocation per group that gets an element and none for a group
// that stays empty: a group is allocated when its first element arrives,
// sized for everything still unread, and never regrown.
//
// Both groups have the type of vs, as the slices package's functions
// answer: a `type Scores []int` comes back as two Scores.
//
// Usage:
//
//	evens, odds := morfocollections.Partition(morfoio.ReadLn[int](),
//		func(v int) bool { return v%2 == 0 })
func Partition[S ~[]E, E any](vs S, pred func(E) bool) (S, S) {
	var kept, rest S
	for i, v := range vs {
		if pred(v) {
			if kept == nil {
				kept = make(S, 0, len(vs)-i)
			}
			kept = append(kept, v)
		} else {
			if rest == nil {
				rest = make(S, 0, len(vs)-i)
			}
			rest = append(rest, v)
		}
	}
	return kept, rest
}
