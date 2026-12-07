// Package morfosets holds the relations between two sets. A set here is
// a map[T]struct{} — the idiomatic Go set, and what maps.Keys composes
// with; the empty struct carries no bit of information to get wrong,
// where a map[T]bool has a second meaningless state, a key present with
// false. Callers holding a map[T]bool convert once rather than have
// these functions guess.
//
// It reads no input of its own — compose it with morfoio.
// See docs/modules/sets.md.
package morfosets

// IsSubset reports whether every element of s is in other. An empty s is
// a subset of anything, and equal sets are subsets of each other.
//
// The relation Rust's HashSet.is_subset and Python's issubset name, which
// Go has no set type to hang off: the fold is a four-line loop over a
// map today, and golang/go #77052 — a sets package — is open, not
// agreed. The argument order follows the reading: IsSubset(s, other)
// asks whether s is contained in other.
//
// Allocates nothing and stops at the first counterexample, so
// O(min(len(s), len(other))) lookups.
//
//	nested := morfosets.IsSubset(chosen, allowed)
func IsSubset[T comparable](s, other map[T]struct{}) bool {
	if len(s) > len(other) {
		return false
	}
	for v := range s {
		if _, ok := other[v]; !ok {
			return false
		}
	}
	return true
}
