package morfocollections

import "iter"

// ChunkBy yields the runs of s: consecutive elements stay in one run
// while same holds for each neighbouring pair, and a new run opens where
// it does not. []int{1, 1, 2, 3, 3} with == gives [1 1] [2] [3 3]. An
// empty or nil s yields nothing.
//
// What Rust and C++ spell chunk_by, Python itertools.groupby and Ruby
// chunk_while; the run-by-run counterpart of GroupBy, which gathers by
// key across the whole slice. Go writes the loop by hand, and the final
// run is the easiest thing in it to drop.
//
// same takes two neighbours, as Rust's and C++'s chunk_by take them. For
// a key, write func(a, b E) bool { return key(a) == key(b) }. It is
// called once per neighbouring pair, len(s)-1 times over a full
// iteration, lazily as the runs are drawn.
//
// Each run is a subslice, as slices.Chunk yields them: it aliases the
// caller's own array, and its capacity is clipped to its length, so an
// append to one cannot overwrite the next. Collect the ones to keep with
// slices.Clone. Nothing is allocated per run.
//
// Usage:
//
//	same := func(a, b int) bool { return a%2 == b%2 }
//	for run := range morfocollections.ChunkBy(morfoio.ReadLn[int](), same) {
//		morfoio.Print(run)
//	}
func ChunkBy[S ~[]E, E any](s S, same func(a, b E) bool) iter.Seq[S] {
	return func(yield func(S) bool) {
		for start := 0; start < len(s); {
			end := start + 1
			for end < len(s) && same(s[end-1], s[end]) {
				end++
			}
			if !yield(s[start:end:end]) {
				return
			}
			start = end
		}
	}
}
