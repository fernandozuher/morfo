package morfomath

// Lcm folds the least common multiple over vs. An empty or nil slice
// gives 1, the fold's identity (lcm(1, x) = x), matching Python's
// math.lcm() with no arguments; any 0 in vs makes the result 0.
//
// Each step divides by the gcd before multiplying (a/g*b), so the
// intermediate stays as small as the math allows — but the true lcm
// itself can exceed the element type, and then it wraps, Go's defined
// overflow behavior, same as Sum.
//
// Usage:
//
//	lcmOfA := morfomath.Lcm(morfoio.ReadLn[int]())
func Lcm[T Integer](vs []T) T {
	var acc T = 1
	for _, v := range vs {
		acc = lcm2(acc, v)
	}
	return acc
}

func lcm2[T Integer](a, b T) T {
	if a == 0 || b == 0 {
		return 0
	}
	m := a / gcd2(a, b) * b
	if m < 0 {
		return -m
	}
	return m
}
