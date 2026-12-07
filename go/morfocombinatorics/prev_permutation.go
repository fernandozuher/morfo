package morfocombinatorics

import (
	"cmp"
	"slices"
)

// PrevPermutation rearranges vs in place into the previous arrangement
// in lexicographic order and reports whether there was one — the mirror
// of NextPermutation. On an ascending vs there is not: it is left
// wrapped around to descending and the result is false.
//
// The contract std::prev_permutation has in C++. Same terms as
// NextPermutation throughout: false and no change for an empty or
// single-element vs, duplicates walked once each, the host's own < with
// no comparator arm, and no allocation.
//
//	arr := morfoio.ReadLn[int]()
//	slices.SortFunc(arr, func(a, b int) int { return cmp.Compare(b, a) })
//	for ok := true; ok; ok = morfocombinatorics.PrevPermutation(arr) {
//		morfoio.Print(arr)
//	}
func PrevPermutation[T cmp.Ordered](vs []T) bool {
	// The pivot: the rightmost element with a smaller one after it.
	pivot := len(vs) - 2
	for pivot >= 0 && vs[pivot] <= vs[pivot+1] {
		pivot--
	}
	if pivot < 0 {
		slices.Reverse(vs)
		return false
	}
	successor := len(vs) - 1
	for vs[successor] >= vs[pivot] {
		successor--
	}
	vs[pivot], vs[successor] = vs[successor], vs[pivot]
	slices.Reverse(vs[pivot+1:])
	return true
}
