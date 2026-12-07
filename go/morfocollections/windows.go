package morfocollections

import (
	"fmt"
	"iter"
)

// Windows yields every consecutive run of n elements of vs, sliding by
// one, so each run has exactly n elements and there are len(vs)-n+1 of
// them. A n greater than len(vs) yields nothing, an empty vs yields
// nothing, and a n below 1 panics.
//
// The lazy counterpart slices.Chunk never grew: Chunk cuts blocks that
// do not overlap, where these overlap by n-1. Rust spells it
// slice::windows, and Java Gatherers.windowSliding.
//
// Each window is a subslice, so it aliases the caller's own array:
// writing through one window is visible in the next, and holding one
// keeps the whole backing array alive. Collect the ones to keep with
// slices.Clone. Nothing is allocated per item.
//
// Usage:
//
//	for pair := range morfocollections.Windows(morfoio.ReadLn[int](), 2) {
//		morfoio.Print(pair[1] - pair[0])
//	}
func Windows[S ~[]E, E any](vs S, n int) iter.Seq[S] {
	if n < 1 {
		panic(fmt.Sprintf("morfocollections.Windows: size %d is not positive", n))
	}
	return func(yield func(S) bool) {
		for i := 0; i+n <= len(vs); i++ {
			if !yield(vs[i : i+n : i+n]) {
				return
			}
		}
	}
}
