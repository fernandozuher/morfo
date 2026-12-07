package morfocollections

// Count returns how many values in vs equal target. An empty or nil
// slice counts to zero.
//
// Prefer it over Counter when only one value's frequency is wanted: it
// builds no map, so the extra space is O(1) rather than one entry per
// distinct value.
//
//	candles := morfoio.ReadLn[int]()
//	tallest := morfocollections.Count(candles, slices.Max(candles))
func Count[T comparable](vs []T, target T) int {
	count := 0
	for _, v := range vs {
		if v == target {
			count++
		}
	}
	return count
}
