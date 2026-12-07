package morfoio

import (
	"bufio"
	"bytes"
	"fmt"
	"math"
	"math/rand/v2"
	"strconv"
	"strings"
	"testing"
)

type (
	kelvin  float32
	percent float64
)

func (p percent) String() string { return fmt.Sprintf("%g%%", float64(p)) }

// A floating-point element is written as the shortest decimal text that
// reads back as the same value, with no exponent (docs/modules/io-output.md).
// fmt's %v turns to an exponent at 1e21 and below 1e-4.
func TestTextOfAFloatHasNoExponent(t *testing.T) {
	for _, c := range []struct {
		value any
		want  string
	}{
		{1234567.0, "1234567"},
		{123456789.125, "123456789.125"},
		{0.1, "0.1"},
		{0.30000000000000004, "0.30000000000000004"},
		{1.0 / 3.0, "0.3333333333333333"},
		{2.0, "2"},
		{-3.0, "-3"},
		{1e21, "1000000000000000000000"},
		{1e23, "100000000000000000000000"},
		{1e-7, "0.0000001"},
		{0.00001, "0.00001"},
		{math.SmallestNonzeroFloat64, "0." + strings.Repeat("0", 323) + "5"},
		{math.MaxFloat64, "17976931348623157" + strings.Repeat("0", 292)},
		{math.Copysign(0, -1), "-0"},
		{float32(0.1), "0.1"},
		{float32(16777216), "16777216"},
		{float32(2.5e-5), "0.000025"},
		{float32(math.MaxFloat32), "34028235" + strings.Repeat("0", 31)},
		// A float type of the caller's own is a float all the same.
		{celsius(1e-7), "0.0000001"},
		{kelvin(1e21), "1000000000000000000000"},
		// One that says how it is written is asked.
		{percent(1e-7), "1e-07%"},
		// What is not a number of digits keeps Go's spelling.
		{math.NaN(), "NaN"},
		{math.Inf(1), "+Inf"},
		{math.Inf(-1), "-Inf"},
		// And nothing else changes.
		{7, "7"},
		{"1e21", "1e21"},
		{true, "true"},
		{point{1, 2}, "{1 2}"},
		{nil, "<nil>"},
	} {
		if got := text(c.value); got != c.want {
			t.Errorf("text(%v) = %q, want %q", c.value, got, c.want)
		}
	}
}

func TestTextOfAFloatReadsBack(t *testing.T) {
	r := rand.New(rand.NewPCG(2026, 1205))
	for range 200_000 {
		x := math.Float64frombits(r.Uint64())
		if math.IsNaN(x) || math.IsInf(x, 0) {
			continue
		}
		s := text(x)
		if back, err := strconv.ParseFloat(s, 64); err != nil || back != x || strings.ContainsAny(s, "eE") {
			t.Fatalf("text(%v) = %q, which reads back as %v (%v)", x, s, back, err)
		}
		y := math.Float32frombits(r.Uint32())
		if y != y || math.IsInf(float64(y), 0) {
			continue
		}
		s = text(y)
		if back, err := strconv.ParseFloat(s, 32); err != nil || float32(back) != y || strings.ContainsAny(s, "eE") {
			t.Fatalf("text(%v) = %q, which reads back as %v (%v)", y, s, back, err)
		}
	}
}

func TestPrintAndPrintlnWriteFloatsWithNoExponent(t *testing.T) {
	const in = "1234567 123456789.125 1e21 1e-7 0.1\n"
	expect(t, "print/float64", "", in, "1234567 123456789.125 1000000000000000000000 0.0000001 0.1\n")
	expect(t, "println/float64", "", in, "1234567\n123456789.125\n1000000000000000000000\n0.0000001\n0.1\n")
	expect(t, "print/float32", "", "16777216 2.5e-5 0.1\n", "16777216 0.000025 0.1\n")
	expect(t, "println/float32", "", "16777216 2.5e-5\n", "16777216\n0.000025\n")
	expect(t, "print-floats", "", "", "1 0.0000001 x <nil>\n0.0000001\n1000000000000000000000\n")
}

// sameText checks that a line gets for each value what text answers for it,
// after what the line already holds.
func sameText[T any](t *testing.T, values ...T) {
	t.Helper()
	for _, v := range values {
		if got, want := string(appendText([]byte("> "), v)), "> "+text(v); got != want {
			t.Errorf("appendText of %T %v = %q, want %q", v, v, got, want)
		}
	}
}

// The types a line writes with no string of their own are written as text
// writes them, and every other type is text's still.
func TestALineHoldsWhatTextAnswers(t *testing.T) {
	sameText(t, 0, 7, -7, math.MaxInt, math.MinInt)
	sameText[int64](t, 0, -1, math.MaxInt64, math.MinInt64)
	sameText(t, 0.0, math.Copysign(0, -1), 0.1, 1e21, 1e-7, 1234567.0, math.MaxFloat64,
		math.SmallestNonzeroFloat64, math.NaN(), math.Inf(1), math.Inf(-1))
	sameText(t, true, false)
	sameText(t, "", "a b", "1e21", "é\n")
	sameText[float32](t, 0.1, 16777216, 2.5e-5)
	sameText[int8](t, -128, 127)
	sameText[uint64](t, 0, math.MaxUint64)
	sameText(t, celsius(1e-7), celsius(1e21))
	sameText(t, kelvin(1e21))
	sameText(t, percent(1e-7))
	sameText(t, flag(true))
	sameText(t, count(65535))
	sameText(t, point{1, 2})
	sameText[any](t, nil, 7, 1e21, "x")
	sameText(t, []int{1, 2}, nil)

	r := rand.New(rand.NewPCG(2026, 1207))
	for range 100_000 {
		sameText(t, int(r.Uint64()))
		sameText(t, math.Float64frombits(r.Uint64()))
	}
}

// sameLines checks that the values come out of a writer as text's lines,
// through a buffer too small for most of them: a number that does not fit in
// the room left is whole and in its place all the same.
func sameLines[T any](t *testing.T, values ...T) {
	t.Helper()
	var got bytes.Buffer
	var want strings.Builder
	w := bufio.NewWriterSize(&got, 16)
	for _, v := range values {
		writeLine(w, v)
		want.WriteString(text(v))
		want.WriteByte('\n')
	}
	w.Flush()
	if got.String() != want.String() {
		t.Errorf("lines of %T: %q, want %q", values, got.String(), want.String())
	}
}

func TestALineOfItsOwnIsWhatTextAnswers(t *testing.T) {
	sameLines(t, 0, 7, -7, math.MaxInt, math.MinInt, 12345, -1)
	sameLines[int64](t, 0, -1, math.MaxInt64, math.MinInt64)
	sameLines(t, 0.0, math.Copysign(0, -1), 0.1, 1e21, 1e-7, math.MaxFloat64,
		math.SmallestNonzeroFloat64, math.NaN(), math.Inf(1), math.Inf(-1), 2.5)
	sameLines(t, true, false, true, true, false)
	sameLines(t, "", "a b", strings.Repeat("long ", 40), "é", "")
	sameLines[float32](t, 0.1, 16777216, 2.5e-5)
	sameLines(t, celsius(1e-7), celsius(1e21))
	sameLines(t, percent(1e-7), percent(50))
	sameLines(t, point{1, 2}, point{-3, 4})
	sameLines[any](t, nil, 7, 1e21, "x", point{5, 6})

	r := rand.New(rand.NewPCG(2026, 1207))
	ints := make([]int, 20_000)
	floats := make([]float64, 20_000)
	for i := range ints {
		ints[i] = int(r.Uint64() >> (r.Uint64() % 64))
		floats[i] = math.Float64frombits(r.Uint64())
	}
	sameLines(t, ints...)
	sameLines(t, floats...)
}
