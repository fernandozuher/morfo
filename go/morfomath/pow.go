package morfomath

import "fmt"

// Pow returns base raised to exp as an integer of base's own type: square
// and multiply, with no trip through float64.
//
// Go's math.Pow takes and returns float64, and a float64 holds an integer
// exactly only up to 2⁵³, so int(math.Pow(float64(3), float64(34))) is
// wrong past that point as well as long to write. The stdlib's other route
// is big.Int.Exp, three allocations to raise one int.
//
// An exp of 0 gives 1, 0 to the 0 included. A result the type cannot hold
// wraps around, Go's defined overflow behavior, as Sum's does.
//
// exp must be at least 0: a negative power of an integer is not an
// integer. A negative exp panics, as slices.Max does on an empty slice.
//
// O(log exp) multiplications, no allocation.
//
// Usage:
//
//	combinations := morfomath.Pow(alphabet, length)
func Pow[T Integer](base, exp T) T {
	if exp < 0 {
		panic(fmt.Sprintf("morfomath.Pow: exponent %d is negative", exp))
	}
	result := T(1)
	for exp > 0 {
		if exp&1 == 1 {
			result *= base
		}
		base *= base
		exp >>= 1
	}
	return result
}
