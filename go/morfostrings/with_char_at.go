// Package morfostrings holds the operations on text a host leaves to a
// round trip through some other type. It reads no input of its own —
// compose it with morfoio. See docs/modules/strings.md.
package morfostrings

import (
	"fmt"
	"unicode/utf8"
)

// WithCharAt returns s with the rune at index i replaced by c. The
// original is never modified — the name says so — and one allocation is
// made, the string being immutable.
//
// The index is a rune index, not a byte index, and that is the whole
// point. The fold this replaces is b := []byte(s); b[i] = c; s :=
// string(b), which indexes bytes: it silently corrupts any string with a
// multi-byte rune before position i. Java and C# spell the operation
// through a StringBuilder, Python through the slice sandwich s[:i] + c +
// s[i+1:].
//
// An i outside the string panics, as an index out of range does
// anywhere in Go; a negative i is an error rather than a position
// counted from the end, morfocollections.At being where that convention
// lives and a string index that silently wraps being a bug factory.
//
// Usage:
//
//	masked := morfostrings.WithCharAt(morfoio.Read[string](), 0, '*')
func WithCharAt(s string, i int, c rune) string {
	if i < 0 {
		panic(fmt.Sprintf("morfostrings.WithCharAt: negative index %d", i))
	}
	offset, n := 0, 0
	for offset < len(s) {
		_, width := utf8.DecodeRuneInString(s[offset:])
		if n == i {
			return s[:offset] + string(c) + s[offset+width:]
		}
		offset += width
		n++
	}
	panic(fmt.Sprintf("morfostrings.WithCharAt: index %d out of range for %d runes", i, n))
}
