package morfomath

// Sign returns -1, 0 or 1 by the sign of n. The result is int, not T: a
// sign is one of three values, whatever the argument's type.
//
// Go is admitted despite cmp.Compare(n, 0), which does give the same
// three answers: that is a three-way comparison being read as a sign,
// and golang/go's own Sign proposal was rejected, so nothing is coming.
// Rust spells it signum, Java Integer.signum, C# Math.Sign.
//
// (n > 0) - (n < 0) is the branchless spelling the other ports use; Go
// has no arithmetic on bools, so this is the switch. A float type is
// accepted since Number holds one, and then a NaN — neither greater nor
// less than zero — reports 0, and both zeroes report 0 too.
//
// Usage:
//
//	direction := morfomath.Sign(target - position)
func Sign[T Number](n T) int {
	switch {
	case n > 0:
		return 1
	case n < 0:
		return -1
	}
	return 0
}
