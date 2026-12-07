package morfoio

import (
	"fmt"
	"strings"
	"testing"
)

type flag bool

// A token that does not parse is an error, never a silent zero value:
// docs/modules/io-input.md. fmt lets one unknown rune read as a bool false.
func TestParseBoolRejectsAnUnknownLoneRune(t *testing.T) {
	for _, token := range []string{"2", "x", "-", "é", "世", "\x00", "\xff"} {
		checkRejected[bool](t, token)
		checkRejected[flag](t, token)
	}
	for _, tc := range []struct {
		token string
		want  bool
	}{
		{"0", false}, {"1", true}, {"t", true}, {"T", true}, {"f", false}, {"F", false},
		{"true", true}, {"false", false},
	} {
		var got bool
		parse(tc.token, &got)
		if got != tc.want {
			t.Errorf("parse(%q) = %v, want %v", tc.token, got, tc.want)
		}
		var named flag
		parse(tc.token, &named)
		if bool(named) != tc.want {
			t.Errorf("parse(%q) as flag = %v, want %v", tc.token, named, tc.want)
		}
	}
	// Other types whose value prints as false are not disturbed.
	var word string
	parse("x", &word)
	if word != "x" {
		t.Errorf("parse of a one-rune string = %q", word)
	}
}

// A token of one rune costs no more than any other: whether T is a boolean
// is asked of the type, not of the text the value read would format as.
func TestCostALoneRuneIsReadAsAnyOtherToken(t *testing.T) {
	var word string
	one := testing.AllocsPerRun(200, func() { parse("x", &word) })
	two := testing.AllocsPerRun(200, func() { parse("xy", &word) })
	if one > two {
		t.Errorf("parse of a one-rune string allocates %v times, of a two-rune one %v", one, two)
	}
	var bit bool
	if n := testing.AllocsPerRun(200, func() { parse("1", &bit); parse("false", &bit) }); n != 0 {
		t.Errorf("parse of two booleans allocates %v times, want 0", n)
	}
	var named flag
	if n := testing.AllocsPerRun(200, func() { parse("t", &named) }); n > 1 {
		t.Errorf("parse of a named boolean allocates %v times, want at most 1", n)
	}
}

// Every case of the two words is read, as fmt reads them, and nothing that
// only folds to them.
func TestParseBoolWordsInAnyCase(t *testing.T) {
	for token, want := range map[string]bool{"TRUE": true, "True": true, "tRuE": true, "FALSE": false, "fAlSe": false} {
		var got bool
		parse(token, &got)
		if got != want {
			t.Errorf("parse(%q) = %v, want %v", token, got, want)
		}
	}
	for _, token := range []string{"", "tr", "tru", "truee", "true1", "fals", "falſe", "yes", "no", "10", "01", "tt", "+1", " 1"} {
		checkRejected[bool](t, token)
		checkRejected[flag](t, token)
	}
}

func checkRejected[T any](t *testing.T, token string) {
	t.Helper()
	defer func() {
		text := fmt.Sprint(recover())
		if !strings.Contains(text, "morfo: cannot parse") {
			t.Errorf("parse(%q) as %T: panic = %q, want one naming the token", token, *new(T), text)
		}
	}()
	var v T
	parse(token, &v)
	t.Errorf("parse(%q) as %T gave %v, want a panic", token, v, v)
}
