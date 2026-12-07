package morfosets

// IsDisjoint reports whether s and other share no element. Two empty
// sets are disjoint, and so is an empty set with anything; equal
// non-empty sets are not.
//
// The relation Rust's HashSet.is_disjoint and Python's isdisjoint name.
// It walks the smaller set and looks up in the larger, so it allocates
// nothing and costs O(min(len(s), len(other))) lookups, stopping at the
// first shared element.
//
//	safe := morfosets.IsDisjoint(readers, writers)
func IsDisjoint[T comparable](s, other map[T]struct{}) bool {
	small, large := s, other
	if len(large) < len(small) {
		small, large = large, small
	}
	for v := range small {
		if _, ok := large[v]; ok {
			return false
		}
	}
	return true
}
