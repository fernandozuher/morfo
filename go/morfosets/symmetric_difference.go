package morfosets

// SymmetricDifference returns a new set holding the elements in exactly
// one of s and other. Neither input is modified — the distinction from
// C#'s SymmetricExceptWith, which mutates its receiver — and when one is
// empty the result is a copy of the other.
//
// The relation Rust's symmetric_difference and Python's ^ name. One
// allocation and O(len(s)+len(other)) lookups.
//
//	changed := morfosets.SymmetricDifference(before, after)
func SymmetricDifference[T comparable](s, other map[T]struct{}) map[T]struct{} {
	result := make(map[T]struct{}, len(s)+len(other))
	for v := range s {
		if _, ok := other[v]; !ok {
			result[v] = struct{}{}
		}
	}
	for v := range other {
		if _, ok := s[v]; !ok {
			result[v] = struct{}{}
		}
	}
	return result
}
