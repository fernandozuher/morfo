package morfoio

import (
	"bufio"
	"bytes"
	"os"
	"slices"
	"strconv"
	"strings"
	"testing"
)

// allocationsReading counts what read allocates over input, the reader over
// it apart: that one is made before the count starts.
func allocationsReading(input []byte, read func()) float64 {
	source := bytes.NewReader(input)
	reader = bufio.NewReaderSize(source, 4096)
	return testing.AllocsPerRun(20, func() {
		source.Reset(input)
		reader.Reset(source)
		read()
	})
}

// A number is parsed where the tokenizer found it: reading n of them costs
// the slice they go into, and nothing per token. The tokens here cross the
// reader's buffer many times over.
func TestCostANumberIsReadWithNoAllocationOfItsOwn(t *testing.T) {
	const n = 5000
	var text strings.Builder
	for i := range n {
		text.WriteString(strconv.Itoa(i*7919 - 12345))
		text.WriteString([]string{" ", "\n", "\t ", "\r\n"}[i%4])
	}
	input := []byte(text.String())
	for name, read := range map[string]func(){
		"ReadN[int]":     func() { ReadN[int](n) },
		"ReadN[int64]":   func() { ReadN[int64](n) },
		"ReadN[int32]":   func() { ReadN[int32](n) },
		"ReadN[celsius]": func() { ReadN[celsius](n) },
		"ReadN[float64]": func() { ReadN[float64](n) },
		"Read[int]": func() {
			for range n {
				Read[int]()
			}
		},
		"SkipInputN": func() { SkipInputN(n) },
	} {
		if made := allocationsReading(input, read); made > 4 {
			t.Errorf("%s made %v allocations for %d tokens, want the result's alone", name, made, n)
		}
	}
}

// A string is the one allocation it has to be.
func TestCostAStringTokenIsOneAllocation(t *testing.T) {
	const n = 5000
	input := []byte(strings.Repeat("word é\n", n/2))
	if made := allocationsReading(input, func() { ReadN[string](n) }); made > n+4 {
		t.Errorf("ReadN[string] made %v allocations for %d tokens", made, n)
	}
}

// A line is read as a line: its text, its fields and the result.
func TestCostALineIsReadWithNoAllocationPerToken(t *testing.T) {
	const n = 5000
	input := []byte(strings.Repeat("12345 ", n) + "\n")
	if made := allocationsReading(input, func() { ReadLn[int]() }); made > 24 {
		t.Errorf("ReadLn[int] made %v allocations for %d tokens on a line", made, n)
	}
	if made := allocationsReading(input, func() { SkipInputLn() }); made > 24 {
		t.Errorf("SkipInputLn made %v allocations for a line of %d tokens", made, n)
	}
}

// discardStdout sends what the test prints nowhere, until it ends.
func discardStdout(t *testing.T) {
	null, err := os.OpenFile(os.DevNull, os.O_WRONLY, 0)
	if err != nil {
		t.Fatal(err)
	}
	stdout := os.Stdout
	os.Stdout = null
	t.Cleanup(func() {
		os.Stdout = stdout
		null.Close()
	})
}

// A line is built in one buffer and written from it: an element costs the
// bytes it adds, not a string of its own, and the buffer is the line's size
// from the start when its elements are short.
func TestCostPrintBuildsItsLineInOneBuffer(t *testing.T) {
	discardStdout(t)

	const n = 1000
	ints := make([]int, n)
	floats := make([]float64, n)
	words := make([]string, n)
	for i := range n {
		ints[i] = i*7919 - 12345
		floats[i] = float64(i) + 0.5
		words[i] = strconv.Itoa(i)
	}
	for name, print := range map[string]func(){
		"PrintSep of int":     func() { PrintSep(ints, ", ") },
		"Print of int":        func() { Print(ints) },
		"PrintSep of float64": func() { PrintSep(floats, " ") },
		"PrintSep of string":  func() { PrintSep(words, " ") },
	} {
		if made := testing.AllocsPerRun(20, print); made > 8 {
			t.Errorf("%s made %v allocations for %d elements, want the line's alone", name, made, n)
		}
	}
}

// A line of its own is written where the others are, in the call's buffer:
// the call costs that buffer, and nothing per element.
func TestCostPrintlnWritesAnElementIntoItsBuffer(t *testing.T) {
	discardStdout(t)

	const n = 1000
	ints := make([]int, n)
	floats := make([]float64, n)
	words := make([]string, n)
	for i := range n {
		ints[i] = i*7919 - 12345
		floats[i] = float64(i) + 0.5
		words[i] = strconv.Itoa(i)
	}
	for name, print := range map[string]func(){
		"Println of int":     func() { Println(ints) },
		"Println of float64": func() { Println(floats) },
		"Println of string":  func() { Println(words) },
		"PrintlnSeq of int":  func() { PrintlnSeq(slices.Values(ints)) },
	} {
		if made := testing.AllocsPerRun(20, print); made > 8 {
			t.Errorf("%s made %v allocations for %d elements, want the buffer's alone", name, made, n)
		}
	}
}
