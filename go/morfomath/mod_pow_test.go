package morfomath

import (
	"math"
	"math/big"
	"math/rand/v2"
	"testing"
)

func TestModPow(t *testing.T) {
	tests := []struct {
		name           string
		base, exp, mod int
		want           int
	}{
		{"small", 3, 4, 5, 1},
		{"contest modulus", 3, 200, 1_000_000_007, 136318165},
		{"negative base is reduced into [0, mod)", -2, 3, 5, 2},
		{"negative base, even power", -2, 2, 5, 4},
		{"negative base a multiple of mod", -10, 3, 5, 0},
		{"exp 0 gives 1", 7, 0, 13, 1},
		{"exp 0 with mod 1 gives 0", 7, 0, 1, 0},
		{"mod 1 gives 0", 123, 45, 1, 0},
		{"base 0", 0, 5, 7, 0},
		{"0 to the 0", 0, 0, 7, 1},
		{"base above mod", 17, 3, 5, 3},
		{"exp 1 reduces only", 17, 1, 5, 2},
		{"the largest int modulus", 2, 62, math.MaxInt, 1 << 62},
		{"the largest int base", math.MaxInt, 2, math.MaxInt, 0},
		{"the smallest int base", math.MinInt, 1, 7, 6}, // -2⁶³ mod 7
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := ModPow(tt.base, tt.exp, tt.mod); got != tt.want {
				t.Errorf("ModPow(%d, %d, %d) = %d, want %d", tt.base, tt.exp, tt.mod, got, tt.want)
			}
			want := bigModPow(big.NewInt(int64(tt.base)), big.NewInt(int64(tt.exp)), big.NewInt(int64(tt.mod))).Int64()
			if int64(tt.want) != want {
				t.Errorf("the table's %d disagrees with big.Int's %d", tt.want, want)
			}
		})
	}
}

// bigModPow is the reference: big.Int.Exp, with Python's sign convention
// — the result in [0, mod) whatever base's sign.
func bigModPow(base, exp, mod *big.Int) *big.Int {
	b := new(big.Int).Mod(base, mod) // Euclidean, so already non-negative
	return new(big.Int).Exp(b, exp, mod)
}

func TestModPowAgainstBigInt(t *testing.T) {
	r := rand.New(rand.NewPCG(1, 2))
	for i := range 5000 {
		var mod int64
		switch i % 4 {
		case 0:
			mod = r.Int64N(1<<20) + 1
		case 1:
			mod = r.Int64N(math.MaxInt64) + 1
		case 2: // near 2⁶³, where a hand-written product wraps
			mod = math.MaxInt64 - r.Int64N(1<<16)
		default:
			mod = (1 << 32) + r.Int64N(1<<32)
		}
		base := r.Int64() - r.Int64() // either sign
		exp := r.Int64N(1 << 40)
		want := bigModPow(big.NewInt(base), big.NewInt(exp), big.NewInt(mod)).Int64()
		if got := ModPow(base, exp, mod); got != want {
			t.Fatalf("ModPow(%d, %d, %d) = %d, want %d", base, exp, mod, got, want)
		}
	}
}

func TestModPowUnsigned(t *testing.T) {
	r := rand.New(rand.NewPCG(3, 4))
	for i := range 2000 {
		mod := r.Uint64()
		if i%2 == 0 {
			mod = math.MaxUint64 - r.Uint64N(1<<16)
		}
		if mod == 0 {
			mod = 1
		}
		base, exp := r.Uint64(), r.Uint64N(1<<40)
		bm := new(big.Int).SetUint64(mod)
		want := new(big.Int).Exp(new(big.Int).SetUint64(base), new(big.Int).SetUint64(exp), bm).Uint64()
		if got := ModPow(base, exp, mod); got != want {
			t.Fatalf("ModPow(%d, %d, %d) = %d, want %d", base, exp, mod, got, want)
		}
	}
	if got := ModPow[uint8](200, 3, 255); got != uint8(200*200%255*200%255) {
		t.Errorf("ModPow[uint8](200, 3, 255) = %d", got)
	}
}

func TestModPowNarrowTypes(t *testing.T) {
	if got := ModPow[int8](-3, 3, 127); got != 100 { // -27 mod 127
		t.Errorf("ModPow[int8](-3, 3, 127) = %d, want 100", got)
	}
	if got := ModPow[int8](126, 2, 127); got != 1 { // (-1)² — 126² wraps an int8
		t.Errorf("ModPow[int8](126, 2, 127) = %d, want 1", got)
	}
	if got := ModPow[int32](math.MaxInt32-1, 2, math.MaxInt32); got != 1 {
		t.Errorf("ModPow[int32](MaxInt32-1, 2, MaxInt32) = %d, want 1", got)
	}
}

func TestModPowPanics(t *testing.T) {
	tests := []struct {
		name           string
		base, exp, mod int
	}{
		{"mod 0", 2, 3, 0},
		{"negative mod", 2, 3, -5},
		{"negative exp", 2, -1, 5},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Errorf("ModPow(%d, %d, %d) did not panic", tt.base, tt.exp, tt.mod)
				}
			}()
			ModPow(tt.base, tt.exp, tt.mod)
		})
	}
	t.Run("unsigned mod 0", func(t *testing.T) {
		defer func() {
			if recover() == nil {
				t.Error("ModPow[uint](2, 3, 0) did not panic")
			}
		}()
		ModPow[uint](2, 3, 0)
	})
}
