package morfomath

import (
	"math"
	"testing"
)

func TestSaturatingSubInt8(t *testing.T) {
	tests := []struct {
		name string
		a, b int8
		want int8
	}{
		{"no overflow", 3, 2, 1},
		{"a negative result", 2, 3, -1},
		{"subtracting a negative", 1, -2, 3},
		{"exactly the maximum", 100, -27, math.MaxInt8},
		{"overflow clamps high", math.MaxInt8, -1, math.MaxInt8},
		{"the maximum less the minimum", math.MaxInt8, math.MinInt8, math.MaxInt8},
		{"exactly the minimum", -100, 28, math.MinInt8},
		{"underflow clamps low", math.MinInt8, 1, math.MinInt8},
		{"the minimum less the maximum", math.MinInt8, math.MaxInt8, math.MinInt8},
		{"negating the minimum clamps high", 0, math.MinInt8, math.MaxInt8},
		{"zero", math.MinInt8, 0, math.MinInt8},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := SaturatingSub(tt.a, tt.b); got != tt.want {
				t.Errorf("SaturatingSub(%d, %d) = %d, want %d", tt.a, tt.b, got, tt.want)
			}
		})
	}
}

func TestSaturatingSubUint8(t *testing.T) {
	tests := []struct {
		name string
		a, b uint8
		want uint8
	}{
		{"no underflow", 3, 2, 1},
		{"exactly zero", 2, 2, 0},
		{"underflow clamps at zero", 1, 2, 0},
		{"far underflow clamps at zero", 0, math.MaxUint8, 0},
		{"zero", math.MaxUint8, 0, math.MaxUint8},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := SaturatingSub(tt.a, tt.b); got != tt.want {
				t.Errorf("SaturatingSub(%d, %d) = %d, want %d", tt.a, tt.b, got, tt.want)
			}
		})
	}
}

func TestSaturatingSubWidestTypes(t *testing.T) {
	if got := SaturatingSub(int64(math.MinInt64), 1); got != math.MinInt64 {
		t.Errorf("SaturatingSub(MinInt64, 1) = %d", got)
	}
	if got := SaturatingSub(math.MaxInt64, int64(math.MinInt64)); got != math.MaxInt64 {
		t.Errorf("SaturatingSub(MaxInt64, MinInt64) = %d", got)
	}
	if got := SaturatingSub(uint64(0), 1); got != 0 {
		t.Errorf("SaturatingSub(uint64(0), 1) = %d, want 0", got)
	}
	if got := SaturatingSub(math.MinInt, 1); got != math.MinInt {
		t.Errorf("SaturatingSub(MinInt, 1) = %d", got)
	}
}
