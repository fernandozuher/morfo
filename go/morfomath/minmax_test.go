package morfomath

import (
	"math"
	"slices"
	"testing"
)

func TestMinMax(t *testing.T) {
	tests := []struct {
		name   string
		s      []int
		lo, hi int
	}{
		{"one element", []int{7}, 7, 7},
		{"site example", []int{3, 1, 2}, 1, 3},
		{"sorted", []int{1, 2, 3, 4}, 1, 4},
		{"reversed", []int{4, 3, 2, 1}, 1, 4},
		{"all equal", []int{5, 5, 5}, 5, 5},
		{"negatives", []int{-3, 0, -7, 2}, -7, 2},
		{"extremes", []int{0, math.MinInt, math.MaxInt}, math.MinInt, math.MaxInt},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			lo, hi := MinMax(tt.s)
			if lo != tt.lo || hi != tt.hi {
				t.Errorf("MinMax(%v) = %d, %d, want %d, %d", tt.s, lo, hi, tt.lo, tt.hi)
			}
			if lo != slices.Min(tt.s) || hi != slices.Max(tt.s) {
				t.Errorf("MinMax(%v) disagrees with slices.Min and slices.Max", tt.s)
			}
		})
	}
}

func TestMinMaxStrings(t *testing.T) {
	lo, hi := MinMax([]string{"pear", "fig", "banana"})
	if lo != "banana" || hi != "pear" {
		t.Errorf("MinMax of strings = %q, %q", lo, hi)
	}
}

func TestMinMaxKeepsTheFirstOfEqualZeroes(t *testing.T) {
	negZero := math.Copysign(0, -1)
	lo, hi := MinMax([]float64{0, negZero})
	if math.Signbit(lo) || math.Signbit(hi) {
		t.Errorf("MinMax([+0, -0]) = %v, %v, want +0 for both, the first met", lo, hi)
	}
	lo, hi = MinMax([]float64{negZero, 0})
	if !math.Signbit(lo) || !math.Signbit(hi) {
		t.Errorf("MinMax([-0, +0]) = %v, %v, want -0 for both, the first met", lo, hi)
	}
}

func TestMinMaxNaNPropagates(t *testing.T) {
	nan := math.NaN()
	for _, s := range [][]float64{{nan, 1, 2}, {1, nan, 2}, {1, 2, nan}} {
		lo, hi := MinMax(s)
		if !math.IsNaN(lo) || !math.IsNaN(hi) {
			t.Errorf("MinMax(%v) = %v, %v, want NaN, NaN", s, lo, hi)
		}
	}
}

func TestMinMaxDefinedSliceType(t *testing.T) {
	type scores []int
	lo, hi := MinMax(scores{4, 9, 2})
	if lo != 2 || hi != 9 {
		t.Errorf("MinMax(scores) = %d, %d", lo, hi)
	}
}

func TestMinMaxPanicsOnEmpty(t *testing.T) {
	for _, s := range [][]int{{}, nil} {
		func() {
			defer func() {
				if recover() == nil {
					t.Errorf("MinMax(%v) did not panic", s)
				}
			}()
			MinMax(s)
		}()
	}
}
