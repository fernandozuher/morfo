package morfoio

import (
	"errors"
	"fmt"
	"math"
	"reflect"
	"strconv"
	"strings"
)

// Read parses a single whitespace-delimited token from stdin into T. It
// consumes exactly one token and leaves the rest of the line untouched
// for the next read call. This is NOT a full-line read — for that, use
// ReadLn.
//
// Usage:
//
//	n := morfoio.Read[int]()
func Read[T any]() T {
	var v T
	token := nextTokenBytes()
	if parseCommon(string(token), &v) {
		return v
	}
	return parseOther[T](token)
}

// parseOther reads a type parseCommon does not know. Apart from Read:
// reflection takes the value's address, and the value then lives on the heap.
func parseOther[T any](token []byte) T {
	var v T
	parseBytes(token, &v)
	return v
}

// parse is the shared scan step. A token that does not parse as T is a
// panic: a zero value would be indistinguishable from a legitimately-read 0.
//
// A number has a grammar of morfo's own, the same in every port (see
// docs/modules/io-input.md), and is read by strconv: an integer is an
// optional sign and decimal digits, a float decimal digits with an optional
// fraction and exponent, or inf, infinity or nan in any case. fmt.Fscan
// reads "010" as 8, panics on "08", and takes "0x10", "0b11", "1_000" and
// "1p3". Any type whose kind is an integer or a float is read
// so, unless it has a Scan method of its own.
//
// A boolean is one of the forms fmt takes, and is read here too: fmt reads
// a bool from its first rune and takes one it does not know for false, with
// no error, so a lone "x" came back false.
//
// Every other type goes through Fscan, which stops at the first byte that
// cannot extend the value; what is left over decides that the token as a
// whole did not parse.
func parse[T any](token string, out *T) {
	if parseScalar(token, out) {
		return
	}
	parseByScan(token, out)
}

// parseBytes is parse for a token still in the tokenizer's buffer. A number,
// a boolean or a string is read from there; the string made for strconv
// does not outlive the call, so it costs no allocation.
func parseBytes[T any](token []byte, out *T) {
	if parseScalar(string(token), out) {
		return
	}
	parseByScan(string(token), out)
}

// parseByScan reads through fmt what parseScalar does not know.
func parseByScan[T any](token string, out *T) {
	rest := strings.NewReader(token)
	if _, err := fmt.Fscan(rest, out); err != nil {
		panic(fmt.Sprintf("morfo: cannot parse %q as %T: %v", token, *out, err))
	}
	if rest.Len() != 0 {
		panic(fmt.Sprintf("morfo: cannot parse %q as %T: trailing characters", token, *out))
	}
}

// ReadN reads exactly n whitespace-delimited values of type T. Tokens may
// span multiple lines — same stream semantics as Read, just repeated n
// times.
//
// Usage:
//
//	vec := morfoio.ReadN[int](5)
func ReadN[T any](n int) []T {
	out := make([]T, n)
	for i := range n {
		parseBytes(nextTokenBytes(), &out[i])
	}
	return out
}

// ReadNSet is ReadN but deduplicated into a set — the ReadN counterpart to
// ReadLnSet.
//
// Usage:
//
//	s := morfoio.ReadNSet[string](3)
func ReadNSet[T comparable](n int) map[T]struct{} {
	set := make(map[T]struct{}, n)
	for _, v := range ReadN[T](n) {
		set[v] = struct{}{}
	}
	return set
}

// parseScalar reads token into out when T is a number, a boolean or a
// string, and reports whether it is one.
//
// token is not kept: a string is a copy of it, and so is the token a panic
// names. That is what lets parseBytes pass one that lives in a buffer.
func parseScalar[T any](token string, out *T) bool {
	if parseCommon(token, out) {
		return true
	}
	if _, scansItself := any(out).(fmt.Scanner); scansItself {
		return false
	}
	return parseKind(token, out)
}

// parseCommon reads the commonest types, with no reflection: out does not
// leave the caller's frame, so Read's result need not live on the heap.
func parseCommon[T any](token string, out *T) bool {
	switch p := any(out).(type) {
	case *int:
		*p = int(parseInt(token, strconv.IntSize, out))
		return true
	case *int64:
		*p = parseInt(token, 64, out)
		return true
	case *float64:
		*p = parseFloat(token, 64, out)
		return true
	case *bool:
		*p = parseBool(token, out)
		return true
	case *string:
		*p = strings.Clone(token)
		return true
	}
	return false
}

// parseKind reads a type by its kind, which is how a named type is read.
func parseKind[T any](token string, out *T) bool {
	switch value := reflect.ValueOf(out).Elem(); value.Kind() {
	case reflect.Int, reflect.Int8, reflect.Int16, reflect.Int32, reflect.Int64:
		value.SetInt(parseInt(token, value.Type().Bits(), out))
	case reflect.Uint, reflect.Uint8, reflect.Uint16, reflect.Uint32, reflect.Uint64, reflect.Uintptr:
		value.SetUint(parseUint(token, value.Type().Bits(), out))
	case reflect.Float32, reflect.Float64:
		value.SetFloat(parseFloat(token, value.Type().Bits(), out))
	case reflect.Bool:
		value.SetBool(parseBool(token, out))
	case reflect.String:
		value.SetString(strings.Clone(token))
	default:
		return false
	}
	return true
}

// cannotParse panics the way every read does: with the token and the type.
func cannotParse[T any](token string, out *T, why string) {
	panic(fmt.Sprintf("morfo: cannot parse %q as %T: %s", token, *out, why))
}

// parseBool takes the forms fmt takes: 1, t, T and the word true, 0, f, F
// and the word false, a word in any case. strconv.ParseBool knows three
// cases of each word only.
func parseBool[T any](token string, out *T) bool {
	switch {
	case token == "1" || isWord(token, "true"):
		return true
	case token == "0" || isWord(token, "false"):
		return false
	}
	cannotParse(strings.Clone(token), out, "not a boolean")
	return false
}

// isWord reports whether token is word, or its first letter alone, in any
// case of its ASCII letters. word is in lower case.
func isWord(token, word string) bool {
	if len(token) != 1 && len(token) != len(word) {
		return false
	}
	for i := range len(token) {
		if token[i]|0x20 != word[i] {
			return false
		}
	}
	return true
}

// parseInt is strconv.ParseInt in base 10, which is the grammar already:
// an optional sign and ASCII digits, no prefix and no underscore.
func parseInt[T any](token string, bits int, out *T) int64 {
	n, err := strconv.ParseInt(token, 10, bits)
	if err != nil {
		cannotParse(strings.Clone(token), out, reason(err))
	}
	return n
}

// parseUint takes the '+' that strconv.ParseUint does not, and no '-'.
func parseUint[T any](token string, bits int, out *T) uint64 {
	digits := token
	if len(token) > 1 && token[0] == '+' && isDigit(token[1]) {
		digits = token[1:]
	}
	n, err := strconv.ParseUint(digits, 10, bits)
	if err != nil {
		cannotParse(strings.Clone(token), out, reason(err))
	}
	return n
}

// parseFloat checks the token first: strconv.ParseFloat also takes a
// hexadecimal "0x1p-2", and takes no sign before "nan". A number past the
// largest value is its ErrRange, a panic as for an integer; one under the
// smallest rounds to a subnormal or to zero.
func parseFloat[T any](token string, bits int, out *T) float64 {
	word, decimal := floatToken(token)
	switch {
	case word == "nan":
		return math.NaN()
	case word == "" && !decimal:
		cannotParse(strings.Clone(token), out, "not a decimal number")
	}
	f, err := strconv.ParseFloat(token, bits)
	if err != nil {
		cannotParse(strings.Clone(token), out, reason(err))
	}
	return f
}

// floatToken tells what a float token is: one of the words inf, infinity or
// nan, in any case and after an optional sign, or a decimal number,
//
//	[+-]? ( digits [ . [digits] ] | . digits ) ( [eE] [+-]? digits )?
//
// or neither.
func floatToken(token string) (word string, decimal bool) {
	s := token
	if s != "" && (s[0] == '+' || s[0] == '-') {
		s = s[1:]
	}
	switch lower := strings.ToLower(s); lower {
	case "inf", "infinity", "nan":
		return lower, false
	}
	digits := func() int {
		n := 0
		for n < len(s) && isDigit(s[n]) {
			n++
		}
		s = s[n:]
		return n
	}
	inTheNumber := digits()
	if s != "" && s[0] == '.' {
		s = s[1:]
		inTheNumber += digits()
	}
	if inTheNumber == 0 {
		return "", false
	}
	if s != "" && (s[0] == 'e' || s[0] == 'E') {
		s = s[1:]
		if s != "" && (s[0] == '+' || s[0] == '-') {
			s = s[1:]
		}
		if digits() == 0 {
			return "", false
		}
	}
	return "", s == ""
}

func isDigit(c byte) bool { return c >= '0' && c <= '9' }

// reason is what strconv found wrong, without the function name and the
// token it repeats.
func reason(err error) string {
	var numError *strconv.NumError
	if errors.As(err, &numError) {
		return numError.Err.Error()
	}
	return err.Error()
}
