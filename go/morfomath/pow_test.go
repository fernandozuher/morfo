package morfomath

import (
	"math"
	"math/big"
	"math/rand/v2"
	"testing"
)

func TestPow(t *testing.T) {
	tests := []struct {
		name            string
		base, exp, want int
	}{
		{"small", 2, 10, 1024},
		{"exp 0 gives 1", 7, 0, 1},
		{"0 to the 0", 0, 0, 1},
		{"base 0", 0, 5, 0},
		{"exp 1", 9, 1, 9},
		{"negative base, odd power", -2, 3, -8},
		{"negative base, even power", -2, 4, 16},
		{"past what a float64 holds exactly", 3, 34, 16677181699666569},
		{"the last power an int holds", 2, 62, 1 << 62},
		{"wraps around past the type", 2, 64, 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := Pow(tt.base, tt.exp); got != tt.want {
				t.Errorf("Pow(%d, %d) = %d, want %d", tt.base, tt.exp, got, tt.want)
			}
		})
	}
}

// Every int8 base and exponent, against a plain repeated multiplication.
func TestPowExhaustiveInt8(t *testing.T) {
	for b := math.MinInt8; b <= math.MaxInt8; b++ {
		var want int8 = 1
		for e := 0; e <= math.MaxInt8; e++ {
			if got := Pow(int8(b), int8(e)); got != want {
				t.Fatalf("Pow(%d, %d) = %d, want %d", b, e, got, want)
			}
			want *= int8(b)
		}
	}
}

func TestPowUnsigned(t *testing.T) {
	if got := Pow(uint8(2), uint8(7)); got != 128 {
		t.Errorf("Pow(uint8(2), uint8(7)) = %d, want 128", got)
	}
	if got := Pow(uint64(3), uint64(40)); got != 12157665459056928801 {
		t.Errorf("Pow(uint64(3), uint64(40)) = %d", got)
	}
}

// Random int64 powers against big.Int's, cut down to the 64 bits Go wraps to.
func TestPowAgainstBig(t *testing.T) {
	r := rand.New(rand.NewPCG(1, 2))
	mod := new(big.Int).Lsh(big.NewInt(1), 64)
	for range 5000 {
		b, e := int64(r.Uint64()), r.Int64N(2000)
		want := new(big.Int).Exp(big.NewInt(b), big.NewInt(e), mod).Uint64()
		if got := Pow(b, e); uint64(got) != want {
			t.Fatalf("Pow(%d, %d) = %d, want %d", b, e, uint64(got), want)
		}
	}
}

func TestPowNegativeExponentPanics(t *testing.T) {
	defer func() {
		if recover() == nil {
			t.Error("Pow(2, -1) did not panic")
		}
	}()
	Pow(2, -1)
}
