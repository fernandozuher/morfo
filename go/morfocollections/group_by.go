package morfocollections

// GroupBy gathers the elements of s by key: a map from each key to the
// elements that produced it, each group in s's own order — a group is s
// filtered by its key. An empty or nil s gives an empty map, and s
// itself is never modified.
//
// The sibling of Counter, which keeps how many where this keeps which.
// Java's Collectors.groupingBy, JavaScript's Map.groupBy and Ruby's
// Enumerable#group_by are this operation; Go writes the map and the
// append loop by hand.
//
// key is called exactly once per element. The groups come back in a
// map's order, which is none: range over a sorted slices.Collect of
// maps.Keys for a fixed one.
//
// O(n) expected, one hash per element.
//
// Usage:
//
//	byParity := morfocollections.GroupBy(morfoio.ReadLn[int](),
//		func(v int) int { return v % 2 })
func GroupBy[S ~[]E, E any, K comparable](s S, key func(E) K) map[K][]E {
	groups := make(map[K][]E)
	for _, v := range s {
		k := key(v)
		groups[k] = append(groups[k], v)
	}
	return groups
}
