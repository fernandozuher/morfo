package morfocollections

// CountFunc returns how many values in vs satisfy pred. An empty or nil
// slice counts to zero.
//
// The predicate counterpart to Count, named the way slices pairs its own
// value and predicate forms (Contains/ContainsFunc, Index/IndexFunc).
// Like Count it makes one pass and allocates nothing.
//
//	arrivalTimes := morfoio.ReadLn[int]()
//	onTime := morfocollections.CountFunc(arrivalTimes, func(t int) bool { return t <= 0 })
func CountFunc[T any](vs []T, pred func(T) bool) int {
	count := 0
	for _, v := range vs {
		if pred(v) {
			count++
		}
	}
	return count
}
