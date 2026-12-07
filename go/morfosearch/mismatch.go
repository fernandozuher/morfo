package morfosearch

// Mismatch returns the first index at which a and b differ — equally,
// the length of their common prefix. When one is a prefix of the other
// that is min(len(a), len(b)), so the result is always an index into
// both, and either being empty gives 0.
//
// The shape Arrays.mismatch takes in Java, minus its -1: the
// common-prefix reading is total, and a negative answer for equal inputs
// forces a branch at every call site. The equality is the host's own ==,
// as in Search. O(min(n, m)) comparisons, no allocation.
//
//	shared := morfosearch.Mismatch(morfoio.ReadLn[int](), morfoio.ReadLn[int]())
func Mismatch[T comparable](a, b []T) int {
	n := min(len(a), len(b))
	for i := range n {
		if a[i] != b[i] {
			return i
		}
	}
	return n
}
