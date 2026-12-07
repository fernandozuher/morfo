package morfocollections

// ZipLongest pairs a and b element by element until the longer one ends,
// filling the shorter side with fill: ZipLongest([]int{1, 2, 3},
// []int{4, 5}, 0) is [[1 4] [2 5] [3 0]]. Two empty or nil inputs give an
// empty slice, and neither input is modified.
//
// What Python spells itertools.zip_longest. Go has no zip at all, so the
// workaround is a loop to the longer length with a bounds test on each
// side.
//
// Both sides and the fill share one type, which is what lets a pair be a
// plain [2]E rather than two pointers or two values beside an ok flag.
//
// O(max(n, m)) and one new slice.
//
// Usage:
//
//	for _, p := range morfocollections.ZipLongest(arr, other, 0) {
//		morfoio.Print(p[:])
//	}
func ZipLongest[S ~[]E, E any](a, b S, fill E) [][2]E {
	pairs := make([][2]E, max(len(a), len(b)))
	for i := range pairs {
		pairs[i] = [2]E{fill, fill}
		if i < len(a) {
			pairs[i][0] = a[i]
		}
		if i < len(b) {
			pairs[i][1] = b[i]
		}
	}
	return pairs
}
