// Package morfocollections holds operations over collections that are
// neither I/O nor arithmetic. It reads no input of its own — compose it
// with morfoio. See docs/modules/collections.md.
package morfocollections

// Counter returns a frequency map of the values in vs. It reads no input
// of its own — compose it with any of the read functions:
//
//	freq := morfocollections.Counter(morfoio.ReadLn[int]())
//	freq := morfocollections.Counter(morfoio.ReadN[int](5))
//
// The map starts empty and grows with the keys it meets: room for a key
// per value is the memory of the whole input when the keys are few.
func Counter[T comparable](vs []T) map[T]int {
	counts := make(map[T]int)
	for _, v := range vs {
		counts[v]++
	}
	return counts
}
