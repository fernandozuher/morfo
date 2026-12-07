package morfoio

import (
	"bufio"
	"bytes"
	"fmt"
	"io"
	"math"
	"os"
	"regexp"
	"slices"
	"strconv"
	"strings"
	"testing"
	"unicode"
	"unicode/utf8"
)

// The tokenizer driven through its package variable, which the fuzzer needs
// for speed. A second reference, written from the doc: the tokens are
// separated by Unicode whitespace; a line skips leading whitespace, then
// runs to its newline, with a trailing \r dropped.

func feed(data []byte) { reader = bufio.NewReader(bytes.NewReader(data)) }

// sameUnits compares two tokens byte by byte, except that a byte that is not
// UTF-8 in one may be U+FFFD in the other: whether a read preserves such a
// byte is a question recorded in the findings, not something to pin here.
func normalize(s string) string {
	var b strings.Builder
	for i := 0; i < len(s); {
		r, w := utf8.DecodeRuneInString(s[i:])
		if r == utf8.RuneError && w == 1 {
			b.WriteString("�")
		} else {
			b.WriteString(s[i : i+w])
		}
		i += w
	}
	return b.String()
}

type cursor struct {
	s   string
	pos int
}

func (c *cursor) atEnd() bool { return c.pos >= len(c.s) }

func (c *cursor) peek() (rune, int) {
	return utf8.DecodeRuneInString(c.s[c.pos:])
}

func (c *cursor) skipSpace() {
	for !c.atEnd() {
		r, w := c.peek()
		if !unicode.IsSpace(r) {
			return
		}
		c.pos += w
	}
}

// token is the next token, or false at the end of the input.
func (c *cursor) token() (string, bool) {
	c.skipSpace()
	if c.atEnd() {
		return "", false
	}
	start := c.pos
	for !c.atEnd() {
		r, w := c.peek()
		if unicode.IsSpace(r) {
			tok := c.s[start:c.pos]
			c.pos += w // the delimiter goes with its token
			return tok, true
		}
		c.pos += w
	}
	return c.s[start:], true
}

func (c *cursor) line() (string, bool) {
	c.skipSpace()
	if c.atEnd() {
		return "", false
	}
	start := c.pos
	if i := strings.IndexByte(c.s[start:], '\n'); i >= 0 {
		c.pos = start + i + 1
		return strings.TrimSuffix(c.s[start:start+i], "\r"), true
	}
	c.pos = len(c.s)
	return strings.TrimSuffix(c.s[start:], "\r"), true
}

func failure(f func()) (text string, failed bool) {
	defer func() {
		if r := recover(); r != nil {
			text, failed = fmt.Sprint(r), true
		}
	}()
	f()
	return "", false
}

func wantEndOfInput(t *testing.T, what string, f func()) {
	t.Helper()
	text, failed := failure(f)
	if !failed || !strings.Contains(text, "end of input") {
		t.Fatalf("%s past the end: failed=%v %q", what, failed, text)
	}
}

// parseInto calls parse and reports the two outcomes the doc allows: a
// value, or a panic naming the token. Anything else (a runtime error) fails.
func parseInto[T any](t *testing.T, token string) (T, bool) {
	t.Helper()
	var v T
	text, failed := failure(func() { parse(token, &v) })
	if failed {
		if !strings.Contains(text, "morfo: cannot parse") || !strings.Contains(text, strconv.Quote(token)) {
			t.Fatalf("parse(%q) as %T panicked with %q", token, v, text)
		}
		return v, false
	}
	return v, true
}

var (
	integerToken  = regexp.MustCompile(`^[+-]?[0-9]+$`)
	unsignedToken = regexp.MustCompile(`^\+?[0-9]+$`)
	decimalToken  = regexp.MustCompile(`^[+-]?([0-9]+(\.[0-9]*)?|\.[0-9]+)([eE][+-]?[0-9]+)?$`)
	wordToken     = regexp.MustCompile(`^[+-]?(?i:inf|infinity|nan)$`)
	boolWord      = regexp.MustCompile(`^(0|1|[tT]|[fF]|[tT][rR][uU][eE]|[fF][aA][lL][sS][eE])$`)
)

// checkParses holds what every parse must do, against the grammar of
// docs/modules/io-input.md and strconv in base 10 as the reference: a token
// is read exactly when it is in the grammar and its value fits, and then as
// that value.
func checkParses(t *testing.T, token string) {
	t.Helper()
	want, err := strconv.ParseInt(token, 10, 64)
	fits := integerToken.MatchString(token) && err == nil
	if v, ok := parseInto[int64](t, token); ok != fits || (ok && v != want) {
		t.Fatalf("int64 parse of %q = %d, %v; strconv: %d, %v", token, v, ok, want, err)
	}
	small, err := strconv.ParseUint(strings.TrimPrefix(token, "+"), 10, 8)
	fits = unsignedToken.MatchString(token) && err == nil
	if v, ok := parseInto[uint8](t, token); ok != fits || (ok && v != uint8(small)) {
		t.Fatalf("uint8 parse of %q = %d, %v; strconv: %d, %v", token, v, ok, small, err)
	}
	for _, bits := range []int{64, 32} {
		// strconv takes a signed inf and an unsigned nan; the grammar takes both signed.
		reference := strings.TrimLeft(strings.ToLower(token), "+-")
		if reference != "nan" {
			reference = token
		}
		want, err := strconv.ParseFloat(reference, bits)
		fits := wordToken.MatchString(token) || (decimalToken.MatchString(token) && err == nil)
		var v float64
		var ok bool
		if bits == 64 {
			v, ok = parseInto[float64](t, token)
		} else {
			var narrow float32
			narrow, ok = parseInto[float32](t, token)
			v = float64(narrow)
		}
		if ok != fits || (ok && v != want && !(math.IsNaN(want) && math.IsNaN(v))) {
			t.Fatalf("float%d parse of %q = %v, %v; strconv: %v, %v", bits, token, v, ok, want, err)
		}
	}
	if v, ok := parseInto[bool](t, token); ok {
		if !boolWord.MatchString(token) || v != strings.ContainsAny(token[:1], "tT1") {
			t.Fatalf("bool parse of %q = %v", token, v)
		}
	}
	if v, ok := parseInto[string](t, token); !ok || normalize(v) != normalize(token) {
		t.Fatalf("string parse of %q = %q", token, v)
	}
}

const (
	parsedPerInput = 32  // tokens per input given the full parse checks
	parsedLength   = 128 // the longest token worth parsing several ways
)

// exercise is the fuzzer's body and the unit test's: every path through
// the tokenizer on one input.
func exercise(t *testing.T, data []byte) {
	t.Helper()
	s := string(data)

	// Tokens all the way to the end.
	feed(data)
	all := cursor{s: s}
	parsed := 0
	for {
		want, ok := all.token()
		if !ok {
			wantEndOfInput(t, "nextToken", func() { nextToken() })
			break
		}
		got := nextToken()
		if normalize(got) != normalize(want) {
			t.Fatalf("nextToken = %q, want %q", got, want)
		}
		// Parsing is slow, and a short token reaches every path of it.
		if parsed < parsedPerInput && len(want) <= parsedLength {
			parsed++
			checkParses(t, got)
		}
	}

	// Lines all the way to the end, as a plain line and split on whitespace.
	feed(data)
	lines := cursor{s: s}
	for {
		want, ok := lines.line()
		if !ok {
			wantEndOfInput(t, "nextLine", func() { nextLine() })
			break
		}
		if got := nextLine(); normalize(got) != normalize(want) {
			t.Fatalf("nextLine = %q, want %q", got, want)
		}
	}
	feed(data)
	fields := cursor{s: s}
	for {
		want, ok := fields.line()
		if !ok {
			wantEndOfInput(t, "ReadLn", func() { ReadLn[string]() })
			break
		}
		got := ReadLn[string]()
		wantFields := strings.Fields(want)
		if len(got) != len(wantFields) {
			t.Fatalf("ReadLn = %q, want the fields of %q", got, want)
		}
		for i, g := range got {
			if normalize(g) != normalize(wantFields[i]) {
				t.Fatalf("ReadLn[%d] = %q, want %q", i, g, wantFields[i])
			}
		}
	}

	// The two readers share one cursor, which the first bytes steer.
	feed(data)
	mixed := cursor{s: s}
	for i := 0; ; i++ {
		var want string
		var ok bool
		var got func() string
		if len(data) > 0 && data[i%len(data)]&1 == 1 {
			want, ok = mixed.token()
			got = nextToken
		} else {
			want, ok = mixed.line()
			got = nextLine
		}
		if !ok {
			wantEndOfInput(t, "mixed read", func() { got() })
			break
		}
		if v := got(); normalize(v) != normalize(want) {
			t.Fatalf("mixed read %d = %q, want %q", i, v, want)
		}
	}
}

// The seeds a run starts from; they run on every `go test`.
var fuzzSeeds = []string{
	"", " ", "\n", "\t\r\n ", "1", "1 2\n3", "1\r\n2 3\r\n", "  \n\n x", "a b\nc d\n",
	"\xff\xfe 5", "\xc3\x28", "a\x00b \x00", "\xef\xbb\xbf5", " 5　7", "\u0085a b",
	"1.5", "1.5x", "010", "08", "0x10", "0b11", "0o7", "1_000", "1__0", "+5", "-5", "-", "+",
	"--1", "1e400", "1e-400", "-1e308", "0.1", "nan", "NaN", "+Inf", "-inf", "1p3", "0x1p-2",
	"tRuE", "t", "F", "true1", "9223372036854775807", "9223372036854775808",
	"-9223372036854775808", "18446744073709551616", "\r", "a\r\nb\r", "\xf0\x9f\x98\x80 x",
	"\xf0\x9f\x98 x", strings.Repeat("9", 5000), strings.Repeat("a ", 2000),
}

func TestTokenizerOverTheSeeds(t *testing.T) {
	for _, s := range fuzzSeeds {
		exercise(t, []byte(s))
	}
}

// FuzzTokenizer runs as a test over its seeds. `go test -fuzz=FuzzTokenizer
// ./morfoio` searches further; it is not part of the ordinary run.
func FuzzTokenizer(f *testing.F) {
	for _, s := range fuzzSeeds {
		f.Add([]byte(s))
	}
	f.Fuzz(func(t *testing.T, data []byte) {
		exercise(t, data)
	})
}

// The read functions over the same swapped reader, so a coverage report
// sees what the process-level tests in process_test.go cover too.
func TestReadFunctionsInProcess(t *testing.T) {
	feed([]byte("1 2 3 4 5 6 7 8 9\na b c\nx y\n\n10 11 12\n13\n14 15 16 17 18 19 20 21 22\n"))
	a2, b2 := Read2[int, int]()
	a3, b3, c3 := Read3[int, int, int]()
	a4, b4, c4, d4 := Read4[string, string, string, string]()
	if a2 != 1 || b2 != 2 || a3 != 3 || b3 != 4 || c3 != 5 || a4 != "6" || b4 != "7" || c4 != "8" || d4 != "9" {
		t.Errorf("Read2..4 = %v %v %v %v %v %v %v %v %v", a2, b2, a3, b3, c3, a4, b4, c4, d4)
	}
	words := ReadLn[string]()
	if !slices.Equal(words, []string{"a", "b", "c"}) {
		t.Errorf("ReadLn = %v", words)
	}
	SkipInputLn()
	got := ReadN[int](3)
	if !slices.Equal(got, []int{10, 11, 12}) {
		t.Errorf("ReadN = %v", got)
	}
	if set := ReadNSet[int](1); len(set) != 1 {
		t.Errorf("ReadNSet = %v", set)
	}
	SkipInput()
	SkipInputN(1)
	a5, b5, c5, d5, e5 := Read5[int, int, int, int, int]()
	if a5 != 16 || e5 != 20 {
		t.Errorf("Read5 = %v %v %v %v %v", a5, b5, c5, d5, e5)
	}
	feed([]byte("1 1 2\n1 2 3 4 5 6\n1 2 3 4 5 6 7\n1 2 3 4 5 6 7 8\n"))
	if set := ReadLnSet[int](); len(set) != 2 {
		t.Errorf("ReadLnSet = %v", set)
	}
	if a, _, _, _, _, f := Read6[int, int, int, int, int, int](); a != 1 || f != 6 {
		t.Errorf("Read6 = %d, %d", a, f)
	}
	if a, _, _, _, _, _, g := Read7[int, int, int, int, int, int, int](); a != 1 || g != 7 {
		t.Errorf("Read7 = %d, %d", a, g)
	}
	if a, _, _, _, _, _, _, h := Read8[int, int, int, int, int, int, int, int](); a != 1 || h != 8 {
		t.Errorf("Read8 = %d, %d", a, h)
	}
}

func capture(t *testing.T, f func()) string {
	t.Helper()
	saved := os.Stdout
	r, w, err := os.Pipe()
	if err != nil {
		t.Fatal(err)
	}
	os.Stdout = w
	done := make(chan string)
	go func() {
		out, _ := io.ReadAll(r)
		done <- string(out)
	}()
	f()
	w.Close()
	os.Stdout = saved
	return <-done
}

func TestPrintFunctionsInProcess(t *testing.T) {
	if got := capture(t, func() { Print([]int{1, 2}) }); got != "1 2\n" {
		t.Errorf("Print = %q", got)
	}
	if got := capture(t, func() { PrintSep([]string{"a", "b"}, "-") }); got != "a-b\n" {
		t.Errorf("PrintSep = %q", got)
	}
	if got := capture(t, func() { Println([]int{1, 2}) }); got != "1\n2\n" {
		t.Errorf("Println = %q", got)
	}
	if got := capture(t, func() { PrintlnSeq(slices.Values([]string{"x", "y"})) }); got != "x\ny\n" {
		t.Errorf("PrintlnSeq = %q", got)
	}
}
