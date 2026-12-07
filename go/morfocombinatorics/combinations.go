// Package morfocombinatorics enumerates the arrangements of a sequence.
// It reads no input of its own — compose it with morfoio.
// See docs/modules/combinatorics.md.
package morfocombinatorics

import (
	"fmt"
	"iter"
)

// Combinations yields every unordered selection of r elements of vs, as
// an iter.Seq so the C(n, r) of them are never all in memory at once.
// Selections are made by position, not by value: a repeated element
// yields repeated selections, and the order is lexicographic in the
// positions of vs, so vs's own order is what the output follows and vs
// is never sorted.
//
// The shape itertools.combinations has in Python, which Go ships nothing
// of. r == 0 yields exactly one empty selection, r greater than len(vs)
// yields nothing, and a negative r panics.
//
// Each selection is a fresh slice, never a reused scratch buffer, so
// slices.Collect over it is safe rather than len(seq) copies of the last
// one. O(r) time and space per item.
//
// Usage:
//
//	for pair := range morfocombinatorics.Combinations(morfoio.ReadLn[int](), 2) {
//		morfoio.Print(morfomath.Sum(pair))
//	}
func Combinations[T any](vs []T, r int) iter.Seq[[]T] {
	if r < 0 {
		panic(fmt.Sprintf("morfocombinatorics.Combinations: negative size %d", r))
	}
	return func(yield func([]T) bool) {
		n := len(vs)
		if r > n {
			return
		}
		indices := make([]int, r)
		for i := range indices {
			indices[i] = i
		}
		for {
			selection := make([]T, r)
			for i, index := range indices {
				selection[i] = vs[index]
			}
			if !yield(selection) {
				return
			}
			// Advance the rightmost index that has room left, then
			// repack every index after it against it.
			i := r - 1
			for ; i >= 0; i-- {
				if indices[i] != i+n-r {
					break
				}
			}
			if i < 0 {
				return
			}
			indices[i]++
			for j := i + 1; j < r; j++ {
				indices[j] = indices[j-1] + 1
			}
		}
	}
}
