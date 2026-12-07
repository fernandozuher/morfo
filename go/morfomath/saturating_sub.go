package morfomath

// SaturatingSub returns a-b clamped at T's own bounds instead of
// wrapping: SaturatingSub(math.MinInt, 1) is math.MinInt, and on an
// unsigned type it clamps at 0, where the plain difference would wrap to
// that type's maximum. Overflow is detected before it happens, never
// after.
//
// The operation Rust spells i32::saturating_sub and C++26 std::sub_sat.
// Same terms as SaturatingAdd: one comparison and one subtraction, no
// allocation.
//
// Usage:
//
//	remaining := morfomath.SaturatingSub(remaining, spent)
func SaturatingSub[T Integer](a, b T) T {
	low, high := bounds[T]()
	switch {
	case b < 0 && a > high+b:
		return high
	case b > 0 && a < low+b:
		return low
	}
	return a - b
}
