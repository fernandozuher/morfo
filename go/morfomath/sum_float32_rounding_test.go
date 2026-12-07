package morfomath

import (
	"slices"
	"testing"
)

// A float32 sum is the true sum rounded once. The fold runs in float64, so the
// float64 it ends on is rounded a second time; these totals sit one float64
// step from the midpoint of two float32s, where a step taken toward what was
// left below lands on the midpoint and the second rounding goes the wrong way.
func TestSumFloat32BesideAMidpoint(t *testing.T) {
	const (
		one     float32 = 1
		next    float32 = 0x1.000002p0 // the float32 after 1
		after   float32 = 0x1.000004p0 // and the one after that
		halfUlp float32 = 0x1p-24      // half the distance between them
	)
	cases := []struct {
		name string
		in   []float32
		want float32
	}{
		{"just below the upper midpoint", []float32{next, halfUlp, -0x1p-52, 0x1p-60}, next},
		{"just above the lower midpoint", []float32{one, halfUlp, 0x1p-52, -0x1p-60}, next},
		{"the first, negated", []float32{-next, -halfUlp, 0x1p-52, -0x1p-60}, -next},
		{"the second, negated", []float32{-one, -halfUlp, -0x1p-52, 0x1p-60}, -next},
		{"a hair above the lower midpoint", []float32{one, halfUlp, 0x1p-60}, next},
		{"a hair below the upper midpoint", []float32{next, halfUlp, -0x1p-60}, next},
		{"the lower midpoint itself goes to even", []float32{one, halfUlp}, one},
		{"the upper midpoint itself goes to even", []float32{next, halfUlp}, after},
	}
	for _, c := range cases {
		if got := Sum(c.in); got != c.want {
			t.Errorf("%s: Sum(%v) = %x, want %x", c.name, c.in, got, c.want)
		}
		if got := SumSeq(slices.Values(c.in)); got != c.want {
			t.Errorf("%s: SumSeq(%v) = %x, want %x", c.name, c.in, got, c.want)
		}
	}
}
