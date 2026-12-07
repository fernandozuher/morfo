package morfocollections

import "fmt"

// At returns the element of vs at i, where a negative index counts from
// the end: -1 is the last element, -len(vs) the first. It panics when the
// index does not land inside the slice.
//
// Prefer it over vs[len(vs)-1], which names vs twice and needs a local
// when vs is an expression rather than a variable.
//
//	candles := morfoio.ReadLn[int]()
//	tallest := morfocollections.At(candles, -1)
func At[S ~[]E, E any](vs S, i int) E {
	resolved := i
	if resolved < 0 {
		resolved += len(vs)
	}
	if resolved < 0 || resolved >= len(vs) {
		panic(fmt.Sprintf("morfocollections.At: index %d out of range for length %d", i, len(vs)))
	}
	return vs[resolved]
}
