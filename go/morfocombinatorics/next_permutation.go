package morfocombinatorics

import (
	"cmp"
	"slices"
)

// NextPermutation rearranges vs in place into the next arrangement in
// lexicographic order and reports whether there was one. On a descending
// vs there is not: it is left wrapped around to ascending and the result
// is false, which is what makes a do-while loop over every arrangement
// terminate.
//
// The contract std::next_permutation has in C++, which Go ships nothing
// of. An empty or single-element vs has no next arrangement, so it
// returns false and leaves vs alone; duplicates are handled, each
// distinct arrangement being walked once. Ordering is the host's own <,
// with no comparator arm.
//
// It steps one arrangement at a time inside a loop the caller already
// has, allocating nothing — which is what separates it from
// Permutations, enumerating from the outside.
//
// Usage:
//
//	arr := morfoio.ReadLn[int]()
//	slices.Sort(arr)
//	for ok := true; ok; ok = morfocombinatorics.NextPermutation(arr) {
//		morfoio.Print(arr)
//	}
func NextPermutation[T cmp.Ordered](vs []T) bool {
	// The pivot: the rightmost element with a larger one after it.
	pivot := len(vs) - 2
	for pivot >= 0 && vs[pivot] >= vs[pivot+1] {
		pivot--
	}
	if pivot < 0 {
		slices.Reverse(vs)
		return false
	}
	successor := len(vs) - 1
	for vs[successor] <= vs[pivot] {
		successor--
	}
	vs[pivot], vs[successor] = vs[successor], vs[pivot]
	slices.Reverse(vs[pivot+1:])
	return true
}
