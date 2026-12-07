package morfomath

// Signed is the set of types Abs accepts: the signed built-in numeric
// types and any type defined from one. Unsigned types are excluded —
// their absolute value is themselves.
type Signed interface {
	~int | ~int8 | ~int16 | ~int32 | ~int64 | ~float32 | ~float64
}

// Abs returns the absolute value of v — the integer counterpart the
// stdlib's float64-only math.Abs never grew.
//
// The minimum of a signed integer type has no positive counterpart, so
// it wraps to itself — Go's defined overflow behavior. For floats, NaN
// stays NaN and -0.0 stays -0.0 (math.Abs normalizes the latter; a
// comparison-based Abs cannot see the sign of a zero).
//
// Usage:
//
//	distance := morfomath.Abs(catA - mouse)
func Abs[T Signed](v T) T {
	if v < 0 {
		return -v
	}
	return v
}
