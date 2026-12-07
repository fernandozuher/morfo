package morfocollections

import "cmp"

// Merge returns a and b, each already sorted ascending, merged into one
// sorted slice in a single pass: Merge([]int{1, 4, 6}, []int{2, 3, 5}) is
// [1 2 3 4 5 6]. Neither input is modified, and two empty or nil inputs
// give an empty slice.
//
// What C++ spells std::ranges::merge and Python heapq.merge. Go has
// neither, so the workaround is slices.Concat and slices.Sort, which sorts
// again what was already sorted: O((n+m) log(n+m)) for a linear job.
//
// The merge is stable: of two equal elements, the one from a comes first,
// as std::merge puts it. The ordering is cmp.Less, slices.Sort's own, so a
// NaN counts as smaller than every number and inputs sorted by slices.Sort
// merge into what slices.Sort would give.
//
// Unsorted inputs give an unspecified order, never a panic: every element
// of both still appears exactly once.
//
// O(n+m) comparisons and one new slice of n+m.
//
// Usage:
//
//	arr := morfoio.ReadLn[int]()
//	other := morfoio.ReadLn[int]()
//	morfoio.Print(morfocollections.Merge(arr, other))
func Merge[S ~[]E, E cmp.Ordered](a, b S) S {
	merged := make(S, 0, len(a)+len(b))
	i, j := 0, 0
	for i < len(a) && j < len(b) {
		if cmp.Less(b[j], a[i]) {
			merged = append(merged, b[j])
			j++
		} else {
			merged = append(merged, a[i])
			i++
		}
	}
	merged = append(merged, a[i:]...)
	return append(merged, b[j:]...)
}
