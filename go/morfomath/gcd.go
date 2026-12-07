package morfomath

// Integer is the set of types Gcd and Lcm accept: every built-in integer
// type and any type defined from one. Floats are excluded — divisibility
// is an integer notion.
type Integer interface {
	~int | ~int8 | ~int16 | ~int32 | ~int64 |
		~uint | ~uint8 | ~uint16 | ~uint32 | ~uint64 | ~uintptr
}

// Gcd folds the greatest common divisor over vs. An empty or nil slice
// gives 0, the fold's identity (gcd(0, x) = x), matching Python's
// math.gcd() with no arguments.
//
// The result is never negative: each step reduces modulo and the final
// value is flipped if needed, so Gcd([]int{-4, 6}) is 2. The one value
// with no non-negative absolute, the minimum of a signed type, wraps —
// Go's defined overflow behavior.
//
// Returns as soon as the running gcd reaches 1, since nothing divides 1
// but itself and no later element can change the answer.
//
// Usage:
//
//	gcdOfB := morfomath.Gcd(morfoio.ReadLn[int]())
func Gcd[T Integer](vs []T) T {
	var acc T
	for _, v := range vs {
		acc = gcd2(acc, v)
		if acc == 1 {
			return 1
		}
	}
	return acc
}

func gcd2[T Integer](a, b T) T {
	for b != 0 {
		a, b = b, a%b
	}
	if a < 0 {
		return -a
	}
	return a
}
