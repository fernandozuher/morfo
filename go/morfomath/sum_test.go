package morfomath

import (
	"math"
	"math/big"
	"math/rand/v2"
	"slices"
	"testing"
)

func TestSumIntegers(t *testing.T) {
	if got := Sum([]int{1, 2, 3}); got != 6 {
		t.Errorf("Sum = %d, want 6", got)
	}
	if got := Sum([]int(nil)); got != 0 {
		t.Errorf("Sum(nil) = %d, want 0", got)
	}
	// Integers still wrap: the exact path is for floats alone.
	if got := Sum([]uint8{200, 100}); got != 44 {
		t.Errorf("Sum(uint8) = %d, want 44", got)
	}
}

func TestSumFloatsExactly(t *testing.T) {
	cases := []struct {
		name string
		in   []float64
		want float64
	}{
		{"the classic rounding", []float64{0.1, 0.2, 0.3}, 0.6},
		{"cancellation", []float64{1e100, 1, -1e100}, 1},
		{"empty", nil, 0},
		{"a tie broken by what lies below", []float64{1, 1.1102230246251565e-16, 1e-30}, 1.0000000000000002},
		{"an infinity", []float64{math.Inf(1), 1}, math.Inf(1)},
		{"past the range", []float64{1e308, 1e308, -1e308}, math.Inf(1)},
	}
	for _, c := range cases {
		if got := Sum(c.in); got != c.want {
			t.Errorf("%s: Sum = %v, want %v", c.name, got, c.want)
		}
		if got := SumSeq(slices.Values(c.in)); got != c.want {
			t.Errorf("%s: SumSeq = %v, want %v", c.name, got, c.want)
		}
	}
	if got := Sum([]float64{math.Inf(1), math.Inf(-1)}); !math.IsNaN(got) {
		t.Errorf("Sum(inf, -inf) = %v, want NaN", got)
	}
}

func TestSumFloat32RoundsOnce(t *testing.T) {
	// 1 + 2^-24 + 2^-60: rounded to a float64 first it would be a tie, and
	// a tie rounds to 1.
	in := []float32{1, 1.0 / (1 << 24), float32(math.Ldexp(1, -60))}
	if got, want := Sum(in), float32(1.0000001); got != want {
		t.Errorf("Sum = %v, want %v", got, want)
	}
}

func TestSumFloatsAgainstExactArithmetic(t *testing.T) {
	r := rand.New(rand.NewPCG(1, 2))
	for range 5000 {
		n := r.IntN(12)
		vs := make([]float64, n)
		exact := new(big.Rat)
		for i := range vs {
			vs[i] = (r.Float64() - 0.5) * math.Pow(10, float64(r.IntN(40)-20))
			exact.Add(exact, new(big.Rat).SetFloat64(vs[i]))
		}
		want, _ := exact.Float64()
		if got := Sum(vs); got != want {
			t.Fatalf("Sum(%v) = %v, want %v", vs, got, want)
		}
	}
}
