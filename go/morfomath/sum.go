// Package morfomath holds folds over already-materialized collections of
// numbers. It reads no input of its own — compose it with morfoio.
//
// The prefix keeps it clear of the stdlib's own math, so both can be
// imported without an alias. See docs/modules/math.md.
package morfomath

// Number is the set of types Sum accepts: every built-in numeric type
// and any type defined from one. Strings and complex numbers are
// excluded — Sum is for numbers only.
type Number interface {
	~int | ~int8 | ~int16 | ~int32 | ~int64 |
		~uint | ~uint8 | ~uint16 | ~uint32 | ~uint64 | ~uintptr |
		~float32 | ~float64
}

// Sum adds every value in vs. An empty or nil slice sums to zero.
//
// The result is T, not a widened type, so integer overflow wraps — in
// practice only a concern for the explicitly narrow types, int being
// 64-bit everywhere Go runs. Floats are summed exactly: the result is the
// true sum rounded once, so 0.1, 0.2 and 0.3 sum to 0.6. A total past the
// type's range gives an infinity, as a plain loop does.
//
// Usage:
//
//	total := morfomath.Sum(morfoio.ReadLn[int]())
func Sum[T Number](vs []T) T {
	if isFloat[T]() {
		var exact exactSum
		for _, v := range vs {
			exact.add(float64(v))
		}
		return exactResult[T](&exact)
	}
	var total T
	for _, v := range vs {
		total += v
	}
	return total
}
