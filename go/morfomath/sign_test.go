package morfomath

import (
	"math"
	"testing"
)

func TestSign(t *testing.T) {
	tests := []struct {
		name string
		n    int
		want int
	}{
		{"positive", 42, 1},
		{"negative", -42, -1},
		{"zero", 0, 0},
		{"one", 1, 1},
		{"minus one", -1, -1},
		{"the maximum", math.MaxInt, 1},
		{"the minimum", math.MinInt, -1},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := Sign(tt.n); got != tt.want {
				t.Errorf("Sign(%d) = %d, want %d", tt.n, got, tt.want)
			}
		})
	}
}

func TestSignUnsigned(t *testing.T) {
	if got := Sign(uint8(0)); got != 0 {
		t.Errorf("Sign(uint8(0)) = %d, want 0", got)
	}
	if got := Sign(uint8(3)); got != 1 {
		t.Errorf("Sign(uint8(3)) = %d, want 1", got)
	}
}

func TestSignFloat(t *testing.T) {
	tests := []struct {
		name string
		n    float64
		want int
	}{
		{"positive", 0.5, 1},
		{"negative", -0.5, -1},
		{"zero", 0, 0},
		{"negative zero", math.Copysign(0, -1), 0},
		{"positive infinity", math.Inf(1), 1},
		{"negative infinity", math.Inf(-1), -1},
		{"NaN is neither", math.NaN(), 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := Sign(tt.n); got != tt.want {
				t.Errorf("Sign(%v) = %d, want %d", tt.n, got, tt.want)
			}
		})
	}
}

func TestSignNamedType(t *testing.T) {
	type delta int32
	if got := Sign(delta(-7)); got != -1 {
		t.Errorf("Sign on a named type = %d, want -1", got)
	}
}
