package morfoio

import (
	"bufio"
	"fmt"
	"iter"
	"os"
	"reflect"
	"strconv"
)

// printlnBufferSize is how much output accumulates before a write reaches
// os.Stdout. os.Stdout is unbuffered, so a bare fmt.Println per element is
// one write(2) syscall per line — 20 000 of them for a 20 000-line answer,
// against 27 for the same output through this buffer. Every Println below
// therefore buffers and flushes before returning: within the call, so
// there is no package-level writer to flush at exit (Go gives a library no
// hook for that) and no way for buffered output to escape past the call
// and land out of order with the caller's own printing.
const printlnBufferSize = 1 << 16

// text is how one element is written: as fmt's %v writes it, except a float.
//
// A float goes out as the shortest decimal text that reads back as the same
// value, with no exponent: 0.0000001 and 1000000000000000000000, where %v
// writes 1e-07 and 1e+21. A judge compares text, and docs/modules/io-output.md
// gives every port this one. A float type of the caller's own is written the
// same way, unless it says how it is written (fmt.Formatter, fmt.Stringer,
// error), in which case it is asked.
func text(v any) string {
	switch x := v.(type) {
	case float64:
		return strconv.FormatFloat(x, 'f', -1, 64)
	case float32:
		return strconv.FormatFloat(float64(x), 'f', -1, 32)
	case fmt.Formatter, fmt.Stringer, error:
		return fmt.Sprint(v)
	}
	switch value := reflect.ValueOf(v); value.Kind() {
	case reflect.Float64:
		return strconv.FormatFloat(value.Float(), 'f', -1, 64)
	case reflect.Float32:
		return strconv.FormatFloat(value.Float(), 'f', -1, 32)
	}
	return fmt.Sprint(v)
}

// appendText appends to line what text answers for v. The commonest types,
// the ones parseCommon reads, are written where the line is: no string is
// made for one, and it is not put in an interface on the heap to be asked
// what it is. Any other type goes through text.
func appendText[T any](line []byte, v T) []byte {
	switch x := any(v).(type) {
	case int:
		return strconv.AppendInt(line, int64(x), 10)
	case int64:
		return strconv.AppendInt(line, x, 10)
	case float64:
		return strconv.AppendFloat(line, x, 'f', -1, 64)
	case bool:
		return strconv.AppendBool(line, x)
	case string:
		return append(line, x...)
	}
	return append(line, text(v)...)
}

// Print prints every element of vs on one line, space-separated.
//
// Usage:
//
//	morfoio.Print([]int{1, 2, 3})
func Print[T any](vs []T) {
	PrintSep(vs, " ")
}

// PrintSep is Print with an explicit separator instead of a space.
//
// Usage:
//
//	morfoio.PrintSep([]int{1, 2, 3}, ", ")
//
// The line is built in one buffer and written from it, in one write: nothing
// of it is out before its last element has been formatted.
func PrintSep[T any](vs []T, sep string) {
	line := make([]byte, 0, len(vs)*(len(sep)+1)+1)
	for i, v := range vs {
		if i > 0 {
			line = append(line, sep...)
		}
		line = appendText(line, v)
	}
	line = append(line, '\n')
	os.Stdout.Write(line)
}

// writeLine writes v and a newline to w. A number or a boolean is formatted
// in the room w has left, which is where it is going: bufio hands that room
// out for this, and takes what did not fit in it as any other write. A
// string is copied in as it is, and any other type is text's.
func writeLine[T any](w *bufio.Writer, v T) {
	switch x := any(v).(type) {
	case int, int64, float64, bool:
		w.Write(appendText(w.AvailableBuffer(), v))
	case string:
		w.WriteString(x)
	default:
		w.WriteString(text(v))
	}
	w.WriteByte('\n')
}

// Println prints each element of vs on its own line.
//
// Usage:
//
//	morfoio.Println([]int{1, 2, 3})
func Println[T any](vs []T) {
	w := bufio.NewWriterSize(os.Stdout, printlnBufferSize)
	defer w.Flush()

	for _, v := range vs {
		writeLine(w, v)
	}
}

// PrintlnSeq is Println over a lazy sequence instead of a slice, so an
// iterator chain prints without being collected first.
//
// It is a second name rather than a widened Println because Go cannot infer T
// from a constraint unioning []T with iter.Seq[T] — one function accepting both
// would force every call site to spell its type arguments out.
//
// Usage:
//
//	morfoio.PrintlnSeq(slices.Values([]int{1, 2, 3}))
func PrintlnSeq[T any](vs iter.Seq[T]) {
	w := bufio.NewWriterSize(os.Stdout, printlnBufferSize)
	defer w.Flush()

	for v := range vs {
		writeLine(w, v)
	}
}
