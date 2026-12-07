package morfoio

// SkipInputLn reads and discards a full line, for input that must be
// consumed from stdin but isn't otherwise needed. Blank lines are skipped,
// so this discards the next non-blank one; end of input panics, as
// SkipInput does.
//
// Usage:
//
//	morfoio.SkipInputLn()
func SkipInputLn() {
	nextLine()
}
