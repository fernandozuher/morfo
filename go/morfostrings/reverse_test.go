package morfostrings

import (
	"math/rand/v2"
	"slices"
	"strings"
	"testing"
	"unicode/utf8"
)

func TestReverse(t *testing.T) {
	tests := []struct {
		name string
		s    string
		want string
	}{
		{"site example, a two-byte rune", "héllo", "olléh"},
		{"ascii", "hello", "olleh"},
		{"a palindrome", "racecar", "racecar"},
		{"one rune", "é", "é"},
		{"astral plane runes kept whole", "a🙂b😀", "😀b🙂a"},
		{"three-byte runes", "日本語", "語本日"},
		{"a combining mark is its own rune", "éx", "x́e"},
		{"an invalid byte is a unit of its own, kept", "a\xffb", "b\xffa"},
		{"a truncated sequence, byte by byte", "a\xe6\x97b", "b\x97\xe6a"},
		{"empty", "", ""},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := Reverse(tt.s); got != tt.want {
				t.Errorf("Reverse(%q) = %q, want %q", tt.s, got, tt.want)
			}
		})
	}
}

// Against the three lines through []rune it replaces, for valid UTF-8,
// where reversing twice also gives the input back. On arbitrary bytes it
// keeps every byte and the length; it is not an involution there, since
// a stray continuation byte moved after a lead byte can complete it.
func TestReverseAgainstRunes(t *testing.T) {
	r := rand.New(rand.NewPCG(51, 52))
	alphabet := []rune("aZ09 éßΩж日本🙂😀́")
	for range 3000 {
		var b strings.Builder
		for range r.IntN(20) {
			b.WriteRune(alphabet[r.IntN(len(alphabet))])
		}
		s := b.String()
		runes := []rune(s)
		slices.Reverse(runes)
		if got := Reverse(s); got != string(runes) {
			t.Fatalf("Reverse(%q) = %q, want %q", s, got, string(runes))
		}
		if Reverse(string(runes)) != s {
			t.Fatalf("Reverse(Reverse(%q)) is not %q", s, s)
		}
		if !utf8.ValidString(Reverse(s)) {
			t.Fatalf("Reverse(%q) is not valid UTF-8", s)
		}
	}
	for range 3000 {
		raw := make([]byte, r.IntN(20))
		for i := range raw {
			raw[i] = byte(r.IntN(256))
		}
		s := string(raw)
		got := []byte(Reverse(s))
		if !slices.Equal(slices.Sorted(slices.Values(got)), slices.Sorted(slices.Values(raw))) {
			t.Fatalf("Reverse(%q) = %q does not keep every byte", s, got)
		}
	}
}

// A reference over a seeded mix of bytes that may or may not be valid:
// the units are found front to back, the way the doc defines them, and
// laid out back to front.
func TestReverseAgainstForwardUnits(t *testing.T) {
	reference := func(s string) string {
		var units []string
		for i := 0; i < len(s); {
			_, width := utf8.DecodeRuneInString(s[i:])
			units = append(units, s[i:i+width])
			i += width
		}
		slices.Reverse(units)
		return strings.Join(units, "")
	}
	const seed = 77
	r := rand.New(rand.NewPCG(seed, seed))
	alphabet := []byte{0x00, 'a', 0x7f, 0x80, 0x8f, 0xbf, 0xc0, 0xc3, 0xa9, 0xe2, 0x82, 0xac, 0xed, 0xa0, 0xf0, 0x9f, 0x98, 0x80, 0xf4, 0xf5, 0xff}
	for trial := range 20000 {
		b := make([]byte, r.IntN(12))
		for i := range b {
			b[i] = alphabet[r.IntN(len(alphabet))]
		}
		s := string(b)
		if got, want := Reverse(s), reference(s); got != want {
			t.Fatalf("seed %d trial %d: Reverse(%q) = %q, want %q", seed, trial, s, got, want)
		}
	}
}

// O(n) and one allocation, however long the string.
func TestReverseMakesOneAllocation(t *testing.T) {
	for _, s := range []string{"héllo", strings.Repeat("é", 1000)} {
		if got := testing.AllocsPerRun(20, func() { reverseSink = Reverse(s) }); got != 1 {
			t.Errorf("Reverse(%d bytes) made %v allocations, want 1", len(s), got)
		}
	}
}

var reverseSink string
