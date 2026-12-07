package morfoio

import (
	"bytes"
	"fmt"
	"os"
	"os/exec"
	"strconv"
	"strings"
	"testing"
	"time"
)

// morfoio reads os.Stdin through a package variable set up at init, so
// the honest way to test a read is a process with text on its stdin. The
// test binary runs itself with programEnv naming one of the programs below
// (the same re-execution the Go project uses for its os/exec tests).

const (
	programEnv = "MORFO_IO_TEST_PROGRAM"
	argEnv     = "MORFO_IO_TEST_ARG"
)

var programs = map[string]func(string){}

type (
	meters  int32
	word    string
	celsius float64
	point   struct{ X, Y int }
)

func register[T any](name string) {
	programs["read/"+name] = func(string) { fmt.Println(Read[T]()) }
	programs["readn/"+name] = func(arg string) { fmt.Println(ReadN[T](mustInt(arg))) }
	programs["readln/"+name] = func(string) { fmt.Println(ReadLn[T]()) }
	programs["print/"+name] = func(string) { Print(ReadLn[T]()) }
	programs["println/"+name] = func(string) { Println(ReadLn[T]()) }
}

func registerSet[T comparable](name string) {
	programs["readnset/"+name] = func(arg string) { fmt.Println(ReadNSet[T](mustInt(arg))) }
	programs["readlnset/"+name] = func(string) { fmt.Println(ReadLnSet[T]()) }
}

func mustInt(s string) int {
	n, err := strconv.Atoi(s)
	if err != nil {
		panic(err)
	}
	return n
}

func init() {
	register[int]("int")
	register[int8]("int8")
	register[int16]("int16")
	register[int32]("int32")
	register[int64]("int64")
	register[uint]("uint")
	register[uint8]("uint8")
	register[uint16]("uint16")
	register[uint32]("uint32")
	register[uint64]("uint64")
	register[uintptr]("uintptr")
	register[float32]("float32")
	register[float64]("float64")
	register[string]("string")
	register[bool]("bool")
	register[meters]("meters")
	register[word]("word")
	register[celsius]("celsius")

	registerSet[int]("int")
	registerSet[int8]("int8")
	registerSet[uint64]("uint64")
	registerSet[float64]("float64")
	registerSet[string]("string")
	registerSet[bool]("bool")
	registerSet[word]("word")

	programs["read2"] = func(string) { a, b := Read2[int, string](); fmt.Println(a, b) }
	programs["read3"] = func(string) { a, b, c := Read3[int8, string, float64](); fmt.Println(a, b, c) }
	programs["read4"] = func(string) { a, b, c, d := Read4[int8, int16, string, bool](); fmt.Println(a, b, c, d) }
	programs["read5"] = func(string) { a, b, c, d, e := Read5[int8, int16, int32, string, bool](); fmt.Println(a, b, c, d, e) }
	programs["read6"] = func(string) {
		a, b, c, d, e, f := Read6[int8, int16, int32, int64, string, bool]()
		fmt.Println(a, b, c, d, e, f)
	}
	programs["read7"] = func(string) {
		a, b, c, d, e, f, g := Read7[int8, int16, int32, int64, uint8, string, bool]()
		fmt.Println(a, b, c, d, e, f, g)
	}
	programs["read8"] = func(string) {
		a, b, c, d, e, f, g, h := Read8[int8, int16, int32, int64, uint8, float64, string, bool]()
		fmt.Println(a, b, c, d, e, f, g, h)
	}
	programs["read8/meters"] = func(string) {
		a, b, c, d, e, f, g, h := Read8[meters, word, celsius, uint16, uint32, uint, uint64, uintptr]()
		fmt.Println(a, b, c, d, e, f, g, h)
	}
	// A mix: the cursor is one, whichever function moves it.
	programs["mixed"] = func(string) {
		a := Read[int]()
		fmt.Println(ReadLn[string]())
		SkipInput()
		fmt.Println(a, Read[int]())
		SkipInputLn()
		fmt.Println(ReadN[int](2))
		SkipInputN(2)
		fmt.Println(ReadLn[string]())
	}
	programs["skip"] = func(string) { SkipInput(); fmt.Println(Read[string]()) }
	programs["skipn"] = func(arg string) { SkipInputN(mustInt(arg)); fmt.Println(Read[string]()) }
	programs["skipln"] = func(string) { SkipInputLn(); fmt.Println(Read[string]()) }
	programs["skip/eof"] = func(string) { SkipInput(); fmt.Println("after") }
	programs["skipln/eof"] = func(string) { SkipInputLn(); fmt.Println("after") }
	programs["skipn/eof"] = func(arg string) { SkipInputN(mustInt(arg)); fmt.Println("after") }

	// Output.
	programs["print-sep"] = func(arg string) { PrintSep([]int{1, 2, 3}, arg) }
	programs["print-empty"] = func(string) { Print([]int{}) }
	programs["print-nil"] = func(string) { Print[int](nil) }
	programs["print-sep-empty"] = func(string) { PrintSep([]int{}, ",") }
	programs["print-values"] = func(string) {
		Print([]string{"a b", "é"})
		Print([]float64{1.5, -0.25})
		Print([]bool{true, false})
		Print([]point{{1, 2}, {3, 4}})
		Print([]any{1, "x", 2.5, nil})
		PrintSep([]string{"x", "y"}, " | ")
	}
	programs["print-floats"] = func(string) {
		Print([]any{1, 1e-7, "x", nil})
		Println([]celsius{1e-7})
		PrintlnSeq(func(yield func(float64) bool) { yield(1e21) })
	}
	programs["println-empty"] = func(string) { Println([]int{}); Println[string](nil); PrintlnSeq(func(func(int) bool) {}) }
	programs["println-values"] = func(string) {
		Println([]int{1, -2})
		Println([]string{"a b", "é"})
		Println([]float64{1.5})
		Println([]point{{1, 2}})
		PrintlnSeq(func(yield func(string) bool) {
			if yield("first") {
				yield("second")
			}
		})
	}
	programs["println-many"] = func(arg string) {
		n := mustInt(arg)
		values := make([]int, n)
		for i := range values {
			values[i] = i
		}
		Println(values)
	}
	programs["printlnseq-many"] = func(arg string) {
		n := mustInt(arg)
		PrintlnSeq(func(yield func(int) bool) {
			for i := range n {
				if !yield(i) {
					return
				}
			}
		})
	}
	// Each call's own output comes out before the caller's next.
	programs["println-order"] = func(string) {
		fmt.Println("a")
		Println([]int{1, 2})
		fmt.Println("b")
		PrintlnSeq(func(yield func(int) bool) { yield(3) })
		fmt.Println("c")
		Print([]int{4, 5})
		fmt.Println("d")
		PrintSep([]int{6, 7}, ",")
		fmt.Println("e")
	}
	// A lazy sequence is not held until it ends: past the 64 KB buffer the
	// output must already be on the pipe while the sequence is still
	// running, which the sequence proves by waiting for the reader.
	programs["printlnseq-streams"] = func(string) {
		line := strings.Repeat("x", 1023)
		PrintlnSeq(func(yield func(string) bool) {
			for range 200 {
				if !yield(line) {
					return
				}
			}
			var one [1]byte
			if _, err := os.Stdin.Read(one[:]); err != nil {
				panic(err)
			}
			yield("end")
		})
	}
	programs["printlnseq-panics"] = func(string) {
		PrintlnSeq(func(yield func(int) bool) {
			yield(1)
			panic("the sequence failed")
		})
	}
	programs["echo-n-tokens"] = func(arg string) {
		out := ReadN[string](mustInt(arg))
		fmt.Println(len(out))
	}
	// The length of the one token, to compare an enormous input by size.
	programs["token-length"] = func(string) { fmt.Println(len(Read[string]())) }
	programs["line-field-count"] = func(string) { fmt.Println(len(ReadLn[int]())) }
}

func TestMain(m *testing.M) {
	if name := os.Getenv(programEnv); name != "" {
		program, ok := programs[name]
		if !ok {
			fmt.Fprintln(os.Stderr, "no such test program:", name)
			os.Exit(3)
		}
		program(os.Getenv(argEnv))
		os.Exit(0)
	}
	os.Exit(m.Run())
}

type outcome struct {
	stdout, stderr string
	code           int
}

func (o outcome) panicked() bool { return o.code != 0 && strings.Contains(o.stderr, "panic:") }

func self(t *testing.T) string {
	t.Helper()
	exe, err := os.Executable()
	if err != nil {
		t.Fatal(err)
	}
	return exe
}

func child(t *testing.T, program, arg string) *exec.Cmd {
	t.Helper()
	cmd := exec.Command(self(t))
	cmd.Env = append(os.Environ(), programEnv+"="+program, argEnv+"="+arg)
	return cmd
}

func run(t *testing.T, program, arg, stdin string) outcome {
	t.Helper()
	cmd := child(t, program, arg)
	cmd.Stdin = strings.NewReader(stdin)
	var out, errOut bytes.Buffer
	cmd.Stdout, cmd.Stderr = &out, &errOut
	err := cmd.Run()
	code := 0
	if err != nil {
		exitErr, ok := err.(*exec.ExitError)
		if !ok {
			t.Fatalf("%s: %v", program, err)
		}
		code = exitErr.ExitCode()
	}
	return outcome{out.String(), errOut.String(), code}
}

func expect(t *testing.T, program, arg, stdin, want string) {
	t.Helper()
	got := run(t, program, arg, stdin)
	if got.code != 0 {
		t.Errorf("%s(%q): exit %d\n%s", program, stdin, got.code, got.stderr)
		return
	}
	if got.stdout != want {
		t.Errorf("%s(%q): stdout = %q, want %q", program, stdin, got.stdout, want)
	}
}

// expectPanic insists on the documented failure: a panic that names what
// failed, and nothing printed as if it had worked.
func expectPanic(t *testing.T, program, arg, stdin string, mentions ...string) {
	t.Helper()
	got := run(t, program, arg, stdin)
	if !got.panicked() {
		t.Errorf("%s(%q): exit %d with stdout %q, want a panic\n%s", program, stdin, got.code, got.stdout, got.stderr)
		return
	}
	for _, m := range mentions {
		if !strings.Contains(got.stderr, m) {
			t.Errorf("%s(%q): the panic does not mention %q:\n%s", program, stdin, m, got.stderr)
		}
	}
}

func TestReadEveryIntegerWidthAtItsLimits(t *testing.T) {
	cases := []struct{ typ, low, high, below, above string }{
		{"int8", "-128", "127", "-129", "128"},
		{"int16", "-32768", "32767", "-32769", "32768"},
		{"int32", "-2147483648", "2147483647", "-2147483649", "2147483648"},
		{"int64", "-9223372036854775808", "9223372036854775807", "-9223372036854775809", "9223372036854775808"},
		{"int", "-9223372036854775808", "9223372036854775807", "-9223372036854775809", "9223372036854775808"},
		{"uint8", "0", "255", "-1", "256"},
		{"uint16", "0", "65535", "-1", "65536"},
		{"uint32", "0", "4294967295", "-1", "4294967296"},
		{"uint64", "0", "18446744073709551615", "-1", "18446744073709551616"},
		{"uint", "0", "18446744073709551615", "-1", "18446744073709551616"},
		{"uintptr", "0", "18446744073709551615", "-1", "18446744073709551616"},
		{"meters", "-2147483648", "2147483647", "-2147483649", "2147483648"},
	}
	for _, tc := range cases {
		t.Run(tc.typ, func(t *testing.T) {
			expect(t, "read/"+tc.typ, "", tc.low+"\n", tc.low+"\n")
			expect(t, "read/"+tc.typ, "", tc.high+"\n", tc.high+"\n")
			expectPanic(t, "read/"+tc.typ, "", tc.below+"\n", "morfo:", tc.below)
			expectPanic(t, "read/"+tc.typ, "", tc.above+"\n", "morfo:", tc.above)
			expectPanic(t, "read/"+tc.typ, "", "x\n", "morfo:", `"x"`)
			expectPanic(t, "read/"+tc.typ, "", "", "end of input")
		})
	}
}

func TestReadFloatsStringsBools(t *testing.T) {
	expect(t, "read/float64", "", "1.5\n", "1.5\n")
	expect(t, "read/float64", "", "-2e3\n", "-2000\n")
	expect(t, "read/float64", "", "1.7976931348623157e308\n", "1.7976931348623157e+308\n")
	expect(t, "read/float32", "", "1.5\n", "1.5\n")
	expect(t, "read/float32", "", "3.4028235e38\n", "3.4028235e+38\n")
	expect(t, "read/celsius", "", "-273.15\n", "-273.15\n")
	expectPanic(t, "read/float64", "", "1e400\n", "morfo:", "1e400")
	expectPanic(t, "read/float32", "", "1e39\n", "morfo:", "1e39")
	expectPanic(t, "read/float64", "", "abc\n", "morfo:", `"abc"`)
	expectPanic(t, "read/float64", "", "1.5x\n", "morfo:", `"1.5x"`)

	expect(t, "read/string", "", "héllo wörld\n", "héllo\n")
	expect(t, "read/word", "", "  a\tb\n", "a\n")
	expectPanic(t, "read/string", "", "", "end of input")
	expectPanic(t, "read/string", "", "   \n\t\n", "end of input")

	expect(t, "read/bool", "", "true\n", "true\n")
	expect(t, "read/bool", "", "false\n", "false\n")
	expectPanic(t, "read/bool", "", "maybe\n", "morfo:", `"maybe"`)
}

// Two through eight values in a call, left to right, across lines and
// mixed types, the arities each their own generic function.
func TestReadManyEveryArity(t *testing.T) {
	expect(t, "read2", "", "7 x\n", "7 x\n")
	expect(t, "read3", "", "-8 foo 1.5\n", "-8 foo 1.5\n")
	expect(t, "read4", "", "1\n2\n ab\ntrue\n", "1 2 ab true\n")
	expect(t, "read5", "", "1 2 3 ab false\n", "1 2 3 ab false\n")
	expect(t, "read6", "", "1 2\n3 4\n ab true\n", "1 2 3 4 ab true\n")
	expect(t, "read7", "", "1 2 3 4 5 ab false\n", "1 2 3 4 5 ab false\n")
	expect(t, "read8", "", "1 2 3 4 5 1.5 ab true\n", "1 2 3 4 5 1.5 ab true\n")
	expect(t, "read8/meters", "", "-1 w 1.5 2 3 4 5 6\n", "-1 w 1.5 2 3 4 5 6\n")

	// Past the end, and a token in the middle of the list that does not parse.
	expectPanic(t, "read4", "", "1 2 ab\n", "end of input")
	expectPanic(t, "read8", "", "1 2 x 4 5 1.5 ab true\n", "morfo:", `"x"`)
}

func TestReadNAndSets(t *testing.T) {
	expect(t, "readn/int", "0", "", "[]\n")
	expect(t, "readn/int", "3", "1\n2 3\n4", "[1 2 3]\n")
	expect(t, "readn/string", "2", "a b c\n", "[a b]\n")
	expect(t, "readn/float64", "2", "0.5 -1.5", "[0.5 -1.5]\n")
	expect(t, "readn/bool", "2", "true false", "[true false]\n")
	expect(t, "readn/uint8", "2", "0 255\n", "[0 255]\n")
	expect(t, "readn/meters", "1", "5", "[5]\n")
	expectPanic(t, "readn/int", "3", "1 2\n", "end of input")
	expectPanic(t, "readn/int", "2", "1 x\n", "morfo:", `"x"`)

	expect(t, "readnset/int", "4", "3 1 3 2\n", "map[1:{} 2:{} 3:{}]\n")
	expect(t, "readnset/int", "0", "9\n", "map[]\n")
	expect(t, "readnset/string", "2", "b a\n", "map[a:{} b:{}]\n")
	expect(t, "readnset/bool", "2", "true true\n", "map[true:{}]\n")
	expect(t, "readnset/int8", "2", "-128 127\n", "map[-128:{} 127:{}]\n")
	expect(t, "readnset/uint64", "1", "18446744073709551615\n", "map[18446744073709551615:{}]\n")
	expect(t, "readnset/float64", "2", "1.5 1.5\n", "map[1.5:{}]\n")
	expect(t, "readnset/word", "1", "w\n", "map[w:{}]\n")
	expectPanic(t, "readnset/int", "2", "1\n", "end of input")
}

func TestReadLnAndSets(t *testing.T) {
	expect(t, "readln/int", "", "1 2 3\n4\n", "[1 2 3]\n")
	expect(t, "readln/string", "", "a  b\tc", "[a b c]\n")
	expect(t, "readln/float64", "", "1.5\n", "[1.5]\n")
	expect(t, "readln/uint16", "", "0 65535\n", "[0 65535]\n")
	expect(t, "readln/bool", "", "true\n", "[true]\n")
	expect(t, "readln/int", "", "\n\n  \n 1 2\r\n", "[1 2]\n")
	expectPanic(t, "readln/int", "", "", "end of input")
	expectPanic(t, "readln/int", "", "1 x\n", "morfo:", `"x"`)

	expect(t, "readlnset/int", "", "3 1 3\n9\n", "map[1:{} 3:{}]\n")
	expect(t, "readlnset/string", "", "b a b\n", "map[a:{} b:{}]\n")
	expect(t, "readlnset/uint64", "", "1 1\n", "map[1:{}]\n")
	expect(t, "readlnset/float64", "", "1.5\n", "map[1.5:{}]\n")
	expect(t, "readlnset/bool", "", "true\n", "map[true:{}]\n")
	expect(t, "readlnset/word", "", "w\n", "map[w:{}]\n")
	expect(t, "readlnset/int8", "", "-1 -1\n", "map[-1:{}]\n")
	expectPanic(t, "readlnset/int", "", "", "end of input")
}

func TestSkipsMoveTheOneCursor(t *testing.T) {
	expect(t, "mixed", "",
		"1 a b\nskipped 2 trailing words\n\n 3\n4 5 6 7 end of line\n",
		"[a b]\n1 2\n[3 4]\n[7 end of line]\n")
	expect(t, "skip", "", "1 2\n", "2\n")
	expect(t, "skipn", "0", "1 2\n", "1\n")
	expect(t, "skipn", "2", "1\n2 3\n", "3\n")
	expect(t, "skipln", "", "1 2\n3\n", "3\n")
	expect(t, "skipln", "", "\n\n1 2\n3\n", "3\n")
	expectPanic(t, "skip/eof", "", "", "end of input")
	expectPanic(t, "skipln/eof", "", " \n\t\n", "end of input")
	expectPanic(t, "skipn/eof", "2", "1\n", "end of input")
}

// Negative and enormous counts: a panic, or a clean walk off the end of
// the input, and never a hang or an out-of-memory.
func TestHostileCounts(t *testing.T) {
	expectPanic(t, "readn/int", "-1", "1 2\n")
	expectPanic(t, "readn/int", strconv.Itoa(1<<62), "1 2\n")
	expectPanic(t, "readnset/int", strconv.Itoa(1<<62), "1 2\n")
	expectPanic(t, "readnset/int", "-1", "1 2\n")
	expectPanic(t, "skipn/eof", strconv.Itoa(1<<62), "1 2\n", "end of input")
}

func TestHostileInput(t *testing.T) {
	const tokenSize = 4_000_000
	long := strings.Repeat("a", tokenSize)
	expect(t, "token-length", "", long+"\nnext", fmt.Sprintf("%d\n", tokenSize))
	wide := strings.Repeat("世", 1_000_000)
	expect(t, "token-length", "", wide, fmt.Sprintf("%d\n", len(wide)))

	const fields = 500_000
	line := strings.TrimSuffix(strings.Repeat("7 ", fields), " ")
	expect(t, "line-field-count", "", line+"\n", fmt.Sprintf("%d\n", fields))
	expect(t, "line-field-count", "", line, fmt.Sprintf("%d\n", fields))
	expect(t, "echo-n-tokens", strconv.Itoa(fields), line, fmt.Sprintf("%d\n", fields))

	digits := strings.Repeat("9", 300_000)
	expectPanic(t, "read/int", "", digits, "morfo:")

	// A NUL is not whitespace and is not a digit.
	expectPanic(t, "read/int", "", "1\x002\n", "morfo:")
	expect(t, "read/string", "", "a\x00b c\n", "a\x00b\n")
	expect(t, "readln/string", "", "a\x00 b\n", "[a\x00 b]\n")

	// Bytes that are not UTF-8 are not whitespace either: the separators
	// around them still work and the next token is reached. What Read[string]
	// returns for such a token is a question for the author; see the findings.
	expect(t, "skip", "", "\xff\xfe 5\n", "5\n")
	expect(t, "skipn", "2", "\xff \xc3\x28 ok\n", "ok\n")
	expect(t, "skipln", "", "\xff\xfe\n7\n", "7\n")
}

func TestPrintShapes(t *testing.T) {
	expect(t, "print/int", "", "1 -2 3\n", "1 -2 3\n")
	expect(t, "print/string", "", "a é\n", "a é\n")
	expect(t, "print/float64", "", "1.5\n", "1.5\n")
	expect(t, "print/bool", "", "true false\n", "true false\n")
	expect(t, "print/uint8", "", "255\n", "255\n")
	expect(t, "print/meters", "", "5\n", "5\n")
	expect(t, "print-empty", "", "", "\n")
	expect(t, "print-nil", "", "", "\n")
	expect(t, "print-sep-empty", "", "", "\n")
	expect(t, "print-sep", ", ", "", "1, 2, 3\n")
	expect(t, "print-sep", "", "", "123\n")
	expect(t, "print-sep", "é", "", "1é2é3\n")
	expect(t, "print-sep", "\n", "", "1\n2\n3\n")
	expect(t, "print-values", "", "",
		"a b é\n1.5 -0.25\ntrue false\n{1 2} {3 4}\n1 x 2.5 <nil>\nx | y\n")
}

func TestPrintlnShapes(t *testing.T) {
	expect(t, "println/int", "", "1 -2 3\n", "1\n-2\n3\n")
	expect(t, "println/string", "", "a é\n", "a\né\n")
	expect(t, "println/float64", "", "1.5\n", "1.5\n")
	expect(t, "println/bool", "", "true\n", "true\n")
	expect(t, "println/meters", "", "5\n", "5\n")
	expect(t, "println-empty", "", "", "")
	expect(t, "println-values", "", "", "1\n-2\na b\né\n1.5\n{1 2}\nfirst\nsecond\n")
}

// More output than the buffer holds, complete and in order, through both
// spellings.
func TestPrintlnLongOutputIsCompleteAndOrdered(t *testing.T) {
	const n = 200_000
	var want strings.Builder
	for i := range n {
		fmt.Fprintln(&want, i)
	}
	for _, program := range []string{"println-many", "printlnseq-many"} {
		if got := run(t, program, strconv.Itoa(n), ""); got.code != 0 || got.stdout != want.String() {
			t.Errorf("%s: exit %d, %d bytes of output, want %d", program, got.code, len(got.stdout), want.Len())
		}
	}
}

// The buffer lives within the call: each call's output is out before the
// caller's next print.
func TestPrintFamilyFlushesBeforeReturning(t *testing.T) {
	expect(t, "println-order", "", "", "a\n1\n2\nb\n3\nc\n4 5\nd\n6,7\ne\n")
}

// O(1) extra memory rather than the total output: the program blocks with
// its sequence unfinished until the reader has received more than a
// buffer of it. A build that held everything until the end would hang here.
func TestPrintlnSeqStreamsPastTheBuffer(t *testing.T) {
	cmd := child(t, "printlnseq-streams", "")
	stdin, err := cmd.StdinPipe()
	if err != nil {
		t.Fatal(err)
	}
	stdout, err := cmd.StdoutPipe()
	if err != nil {
		t.Fatal(err)
	}
	if err := cmd.Start(); err != nil {
		t.Fatal(err)
	}
	done := make(chan error, 1)
	go func() {
		var total int
		buf := make([]byte, 32*1024)
		sent := false
		for {
			n, err := stdout.Read(buf)
			total += n
			if total >= 64*1024 && !sent {
				sent = true
				if _, werr := stdin.Write([]byte("x")); werr != nil {
					done <- fmt.Errorf("writing to the child: %w", werr)
					return
				}
				stdin.Close()
			}
			if err != nil {
				if total < 200*1024+4 {
					done <- fmt.Errorf("the child stopped at %d bytes", total)
					return
				}
				done <- nil
				return
			}
		}
	}()
	select {
	case err := <-done:
		if err != nil {
			t.Error(err)
		}
	case <-time.After(60 * time.Second):
		// Not a time limit on the work: a guard so a hang is a failure.
		cmd.Process.Kill()
		t.Fatal("the sequence's output never reached the pipe while it was running")
	}
	cmd.Wait()
}

// A failing sequence still leaves the lines before it on the pipe: the
// buffer's flush is deferred.
func TestPrintlnSeqPanicKeepsEarlierOutput(t *testing.T) {
	got := run(t, "printlnseq-panics", "", "")
	if !got.panicked() || !strings.Contains(got.stderr, "the sequence failed") {
		t.Errorf("exit %d, stderr %q", got.code, got.stderr)
	}
	if got.stdout != "1\n" {
		t.Errorf("stdout = %q, want the line before the panic", got.stdout)
	}
}
