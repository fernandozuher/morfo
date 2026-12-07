package morfomath

// SaturatingAdd returns a+b clamped at T's own bounds instead of
// wrapping: SaturatingAdd(math.MaxInt, 1) is math.MaxInt, and on an
// unsigned type SaturatingAdd clamps at that type's maximum the same
// way. Overflow is detected before it happens, never after.
//
// The operation Rust spells i32::saturating_add and C++26 std::add_sat,
// which Go has under no name: the fold is a hand-written bound
// comparison, and it has to be written once per type.
//
// One comparison and one addition, no allocation.
//
// Usage:
//
//	score := morfomath.SaturatingAdd(score, bonus)
func SaturatingAdd[T Integer](a, b T) T {
	low, high := bounds[T]()
	switch {
	case b > 0 && a > high-b:
		return high
	case b < 0 && a < low-b:
		return low
	}
	return a + b
}

// bounds returns the lowest and highest value of T.
//
// ^T(0) is every bit set, which is the maximum of an unsigned type and
// -1 of a signed one — the test for which of the two T is. The lowest
// value of a signed type is its sign bit alone, and the type says which
// bit that is: a 1 at each of the four places it may stand is negative
// at the first that is the sign bit. No loop: for each T the compiler
// folds the four steps into the two constants.
func bounds[T Integer]() (T, T) {
	if allOnes := ^T(0); allOnes > 0 {
		return 0, allOnes
	}
	bit := uint64(1)
	low := T(bit << 7)
	if low > 0 {
		low = T(bit << 15)
	}
	if low > 0 {
		low = T(bit << 31)
	}
	if low > 0 {
		low = T(bit << 63)
	}
	return low, ^low
}
