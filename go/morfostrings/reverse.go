package morfostrings

import (
	"strings"
	"unicode/utf8"
)

// Reverse returns s with its runes in the opposite order: Reverse("héllo")
// is "olléh". s is never modified, the string being immutable, and the
// empty string gives the empty string.
//
// Go has no reverse for a string. The workaround is three lines through
// []rune, and the one-line slip, reversing []byte(s), splits every
// multi-byte rune and hands back invalid UTF-8.
//
// The unit is the rune. A byte that opens no valid UTF-8 sequence is a
// unit of its own and is moved, unchanged, rather than turned into
// U+FFFD as a round trip through []rune would turn it. A combining mark
// is a rune of its own too, so a grapheme cluster built from one comes
// back in its parts — the caveat every host's own reverse carries.
//
// O(n) and one allocation.
//
// Usage:
//
//	fmt.Println(morfostrings.Reverse(morfoio.Read[string]()))
func Reverse(s string) string {
	var reversed strings.Builder
	reversed.Grow(len(s))
	for end := len(s); end > 0; {
		_, width := utf8.DecodeLastRuneInString(s[:end])
		reversed.WriteString(s[end-width : end])
		end -= width
	}
	return reversed.String()
}
