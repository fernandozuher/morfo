package morfosets

// IsSuperset reports whether every element of other is in s — IsSubset
// the other way round, and its mirror rather than a synonym. Any set is
// a superset of the empty set, and only an empty set is a superset of
// another empty one.
//
// The relation Rust's HashSet.is_superset and Python's issuperset name.
// Same cost as IsSubset: no allocation, first counterexample wins.
//
//	covers := morfosets.IsSuperset(allowed, chosen)
func IsSuperset[T comparable](s, other map[T]struct{}) bool {
	return IsSubset(other, s)
}
