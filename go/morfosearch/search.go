// Package morfosearch finds a position in an already-materialized
// sequence: where a subsequence starts, where two sequences part. It
// reads no input of its own — compose it with morfoio.
//
// The prefix keeps it clear of the stdlib's own sort and slices search
// helpers, so both can be imported without an alias.
// See docs/modules/search.md.
package morfosearch

// Search returns the index where sub first occurs inside vs as a
// contiguous run, or -1 when it does not occur. An empty sub is found at
// 0, and a sub longer than vs is never found.
//
// -1 is the answer strings.Index gives for the same question on text,
// and the equality is the host's own ==, as in morfocollections.Count.
// Go's own answer for slices stops at slices.Index, which finds a single
// element; the subsequence form is a hand-written double loop today.
//
// A plain scan, O(n*m) comparisons worst case and no allocation: no
// Boyer-Moore, no KMP, since preprocessing costs a table the caller did
// not ask for.
//
// Usage:
//
//	at := morfosearch.Search(morfoio.ReadLn[int](), []int{1, 2, 3})
func Search[T comparable](vs, sub []T) int {
	if len(sub) == 0 {
		return 0
	}
	if len(sub) > len(vs) {
		return -1
	}
	for i := 0; i <= len(vs)-len(sub); i++ {
		found := true
		for j, v := range sub {
			if vs[i+j] != v {
				found = false
				break
			}
		}
		if found {
			return i
		}
	}
	return -1
}
