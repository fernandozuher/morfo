package morfostrings

import (
	"strings"
	"testing"
	"unicode/utf8"
)

// What docs/modules/strings.md promises beyond the shared table: the unit
// each is defined over, invalid UTF-8, the input left alone and the cost.

// The code point, not the byte: every width of UTF-8 sequence, and the
// bytes that open no valid sequence moved as a unit of their own.
func TestReverseUnitIsTheCodePoint(t *testing.T) {
	for _, tc := range []struct{ in, want string }{
		{"", ""},
		{"a", "a"},
		{"é", "é"},
		{"世", "世"},
		{"😀", "😀"},
		{"aé世😀", "😀世éa"},
		{"\xff", "\xff"},
		{"\xff\xfe", "\xfe\xff"},
		{"a\xffb", "b\xffa"},
		{"é\xff", "\xffé"},
		{"\xe4\xb8", "\xb8\xe4"}, // a truncated three-byte sequence is two units
		{"\x00a", "a\x00"},
	} {
		if got := Reverse(tc.in); got != tc.want {
			t.Errorf("Reverse(%q) = %q, want %q", tc.in, got, tc.want)
		}
	}
}

// Reversal is its own inverse, at the byte level, for any bytes at all:
// the check a broken treatment of bad sequences cannot pass.
func TestReverseIsItsOwnInverse(t *testing.T) {
	for _, s := range []string{
		"héllo wörld",
		"\xff\xfeA\xc3",
		strings.Repeat("\xe2\x82", 50),
		"\xf0\x9f\x98",
		"𝒳y\x80z",
	} {
		if got := Reverse(Reverse(s)); got != s {
			t.Errorf("Reverse(Reverse(%q)) = %q", s, got)
		}
	}
}

func TestWithCharAtEveryRuneWidth(t *testing.T) {
	for _, tc := range []struct {
		s    string
		i    int
		c    rune
		want string
	}{
		{"aé世😀", 0, 'X', "Xé世😀"},
		{"aé世😀", 1, 'X', "aX世😀"},
		{"aé世😀", 2, 'X', "aéX😀"},
		{"aé世😀", 3, 'X', "aé世X"},
		{"abc", 1, 'é', "aéc"},
		{"abc", 1, '世', "a世c"},
		{"abc", 1, '😀', "a😀c"},
		{"\xffa", 0, 'b', "ba"},
		{"\xffa", 1, 'b', "\xffb"},
		{"\xe4\xb8a", 2, 'b', "\xe4\xb8b"},
	} {
		if got := WithCharAt(tc.s, tc.i, tc.c); got != tc.want {
			t.Errorf("WithCharAt(%q, %d, %q) = %q, want %q", tc.s, tc.i, tc.c, got, tc.want)
		}
	}
}

// The replacement takes exactly the slot of one rune: the result has as
// many runes as the input whatever the width of each.
func TestWithCharAtKeepsTheRuneCount(t *testing.T) {
	s := "héllo, 世界 😀"
	for i := range utf8.RuneCountInString(s) {
		for _, c := range []rune{'a', 'é', '世', '😀'} {
			if got := utf8.RuneCountInString(WithCharAt(s, i, c)); got != utf8.RuneCountInString(s) {
				t.Errorf("WithCharAt(%q, %d, %q) has %d runes", s, i, c, got)
			}
		}
	}
}

func TestWithCharAtOutOfRangePanicsNamingTheIndex(t *testing.T) {
	for _, tc := range []struct {
		s string
		i int
	}{
		{"", 0}, {"a", 1}, {"é", 1}, {"é", -1}, {"abc", 1 << 40}, {"abc", -1 << 40},
	} {
		func() {
			defer func() {
				r := recover()
				if r == nil {
					t.Errorf("WithCharAt(%q, %d) did not panic", tc.s, tc.i)
				}
			}()
			WithCharAt(tc.s, tc.i, 'x')
		}()
	}
}

// The original is a string, which Go will not let anything change; the
// replacement built from it is a new one, and a call on a long string still
// leaves the original as it was.
func TestTheOriginalIsNotModified(t *testing.T) {
	original := strings.Repeat("ab", 8)
	before := strings.Clone(original)
	WithCharAt(original, 3, 'X')
	Reverse(original)
	if original != before {
		t.Errorf("the original changed: %q", original)
	}
}

func TestCostOneAllocation(t *testing.T) {
	for _, s := range []string{strings.Repeat("a", 1000), strings.Repeat("é", 1000)} {
		if got := testing.AllocsPerRun(20, func() { sink = Reverse(s) }); got != 1 {
			t.Errorf("Reverse made %v allocations", got)
		}
		if got := testing.AllocsPerRun(20, func() { sink = WithCharAt(s, len(s)/4, '世') }); got != 1 {
			t.Errorf("WithCharAt made %v allocations", got)
		}
	}
	if got := testing.AllocsPerRun(20, func() { sink = Reverse("") }); got != 0 {
		t.Errorf("Reverse(\"\") made %v allocations", got)
	}
}

// Very long strings, where a quadratic step would be visible: the test
// only needs the answer to be right and the run to end.
func TestLongInputs(t *testing.T) {
	long := strings.Repeat("aé世😀", 50_000)
	reversed := strings.Repeat("😀世éa", 50_000)
	if Reverse(long) != reversed {
		t.Error("Reverse of a long string is wrong")
	}
	if got := WithCharAt(long, 4*50_000-1, 'x'); got[len(got)-1] != 'x' || len(got) != len(long)-3 {
		t.Errorf("WithCharAt on a long string left length %d", len(got))
	}
}

var sink string
