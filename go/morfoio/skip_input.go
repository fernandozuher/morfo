package morfoio

// SkipInput reads and discards a single whitespace-delimited token, for
// input that must be consumed from stdin but isn't otherwise needed.
//
// Usage:
//
//	morfoio.SkipInput()
func SkipInput() {
	nextTokenBytes()
}

// SkipInputN reads and discards exactly n whitespace-delimited tokens.
// Tokens may span multiple lines — same stream semantics as SkipInput,
// just repeated n times.
//
// Usage:
//
//	morfoio.SkipInputN(3)
func SkipInputN(n int) {
	for range n {
		nextTokenBytes()
	}
}
