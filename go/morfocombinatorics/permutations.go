package morfocombinatorics

import (
	"fmt"
	"iter"
)

// Permutations yields every ordered selection of r elements of vs, as an
// iter.Seq so the n!/(n-r)! of them are never all in memory at once.
// Selections are made by position, not by value, and the order is
// lexicographic in the positions of vs, exactly as Combinations does.
//
// The shape itertools.permutations has in Python, which Go ships nothing
// of. r == 0 yields exactly one empty selection, r greater than len(vs)
// yields nothing, and a negative r panics; pass len(vs) for every full
// ordering, Go having no default argument to leave r out.
//
// Each selection is a fresh slice, never a reused scratch buffer, so
// slices.Collect over it is safe. O(r) time and space per item.
//
// Usage:
//
//	for order := range morfocombinatorics.Permutations(cities, len(cities)) {
//		morfoio.Print(routeLength(order))
//	}
func Permutations[T any](vs []T, r int) iter.Seq[[]T] {
	if r < 0 {
		panic(fmt.Sprintf("morfocombinatorics.Permutations: negative size %d", r))
	}
	return func(yield func([]T) bool) {
		n := len(vs)
		if r > n {
			return
		}
		indices := make([]int, n)
		for i := range indices {
			indices[i] = i
		}
		// cycles[i] counts how many choices are left for position i.
		cycles := make([]int, r)
		for i := range cycles {
			cycles[i] = n - i
		}
		emit := func() bool {
			selection := make([]T, r)
			for i, index := range indices[:r] {
				selection[i] = vs[index]
			}
			return yield(selection)
		}
		if !emit() {
			return
		}
		for n > 0 {
			advanced := false
			for i := r - 1; i >= 0; i-- {
				cycles[i]--
				if cycles[i] == 0 {
					// Position i is exhausted: rotate its element to
					// the back and refill its count.
					rotateLeft(indices[i:])
					cycles[i] = n - i
					continue
				}
				j := cycles[i]
				indices[i], indices[n-j] = indices[n-j], indices[i]
				if !emit() {
					return
				}
				advanced = true
				break
			}
			if !advanced {
				return
			}
		}
	}
}

// rotateLeft moves the first element of vs to the back, keeping the rest
// in order.
func rotateLeft(vs []int) {
	if len(vs) < 2 {
		return
	}
	first := vs[0]
	copy(vs, vs[1:])
	vs[len(vs)-1] = first
}
