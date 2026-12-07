package morfomath

import (
	"math"
	"testing"
)

func TestBounds(t *testing.T) {
	if low, high := bounds[int8](); low != math.MinInt8 || high != math.MaxInt8 {
		t.Errorf("bounds[int8]() = %d, %d", low, high)
	}
	if low, high := bounds[int16](); low != math.MinInt16 || high != math.MaxInt16 {
		t.Errorf("bounds[int16]() = %d, %d", low, high)
	}
	if low, high := bounds[int32](); low != math.MinInt32 || high != math.MaxInt32 {
		t.Errorf("bounds[int32]() = %d, %d", low, high)
	}
	if low, high := bounds[int64](); low != math.MinInt64 || high != math.MaxInt64 {
		t.Errorf("bounds[int64]() = %d, %d", low, high)
	}
	if low, high := bounds[int](); low != math.MinInt || high != math.MaxInt {
		t.Errorf("bounds[int]() = %d, %d", low, high)
	}
	if low, high := bounds[uint8](); low != 0 || high != math.MaxUint8 {
		t.Errorf("bounds[uint8]() = %d, %d", low, high)
	}
	if low, high := bounds[uint32](); low != 0 || high != math.MaxUint32 {
		t.Errorf("bounds[uint32]() = %d, %d", low, high)
	}
	if low, high := bounds[uint64](); low != 0 || high != math.MaxUint64 {
		t.Errorf("bounds[uint64]() = %d, %d", low, high)
	}
	if low, high := bounds[uint](); low != 0 || high != math.MaxUint {
		t.Errorf("bounds[uint]() = %d, %d", low, high)
	}
}

func TestSaturatingAddInt8(t *testing.T) {
	tests := []struct {
		name string
		a, b int8
		want int8
	}{
		{"no overflow", 1, 2, 3},
		{"negative operands", -1, -2, -3},
		{"mixed signs", 100, -100, 0},
		{"exactly the maximum", 100, 27, math.MaxInt8},
		{"overflow clamps high", math.MaxInt8, 1, math.MaxInt8},
		{"far overflow clamps high", math.MaxInt8, math.MaxInt8, math.MaxInt8},
		{"exactly the minimum", -100, -28, math.MinInt8},
		{"underflow clamps low", math.MinInt8, -1, math.MinInt8},
		{"far underflow clamps low", math.MinInt8, math.MinInt8, math.MinInt8},
		{"the minimum plus the maximum", math.MinInt8, math.MaxInt8, -1},
		{"zero", math.MaxInt8, 0, math.MaxInt8},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := SaturatingAdd(tt.a, tt.b); got != tt.want {
				t.Errorf("SaturatingAdd(%d, %d) = %d, want %d", tt.a, tt.b, got, tt.want)
			}
			if got := SaturatingAdd(tt.b, tt.a); got != tt.want {
				t.Errorf("SaturatingAdd(%d, %d) = %d, want %d — addition commutes", tt.b, tt.a, got, tt.want)
			}
		})
	}
}

func TestSaturatingAddUint8(t *testing.T) {
	tests := []struct {
		name string
		a, b uint8
		want uint8
	}{
		{"no overflow", 1, 2, 3},
		{"exactly the maximum", 200, 55, math.MaxUint8},
		{"overflow clamps high", math.MaxUint8, 1, math.MaxUint8},
		{"far overflow clamps high", math.MaxUint8, math.MaxUint8, math.MaxUint8},
		{"zero", 0, 0, 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := SaturatingAdd(tt.a, tt.b); got != tt.want {
				t.Errorf("SaturatingAdd(%d, %d) = %d, want %d", tt.a, tt.b, got, tt.want)
			}
		})
	}
}

func TestSaturatingAddWidestTypes(t *testing.T) {
	if got := SaturatingAdd(math.MaxInt64, int64(1)); got != math.MaxInt64 {
		t.Errorf("SaturatingAdd(MaxInt64, 1) = %d", got)
	}
	if got := SaturatingAdd(int64(math.MinInt64), -1); got != math.MinInt64 {
		t.Errorf("SaturatingAdd(MinInt64, -1) = %d", got)
	}
	if got := SaturatingAdd(uint64(math.MaxUint64), 1); got != math.MaxUint64 {
		t.Errorf("SaturatingAdd(MaxUint64, 1) = %d", got)
	}
	if got := SaturatingAdd(math.MaxInt, 1); got != math.MaxInt {
		t.Errorf("SaturatingAdd(MaxInt, 1) = %d", got)
	}
}

func TestSaturatingAddNamedType(t *testing.T) {
	type score int8
	if got := SaturatingAdd(score(math.MaxInt8), score(1)); got != math.MaxInt8 {
		t.Errorf("SaturatingAdd on a named type = %d, want the underlying type's bound", got)
	}
}
