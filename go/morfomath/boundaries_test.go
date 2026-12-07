package morfomath

import (
	"math"
	"math/big"
	"slices"
	"testing"
)

// Each type's limits, spelled out in the cases a reader would look for.

func TestSumWrapsAtEachWidth(t *testing.T) {
	if got := Sum([]int8{math.MaxInt8, 1}); got != math.MinInt8 {
		t.Errorf("int8 = %d", got)
	}
	if got := Sum([]int16{math.MaxInt16, 1}); got != math.MinInt16 {
		t.Errorf("int16 = %d", got)
	}
	if got := Sum([]int32{math.MaxInt32, 1}); got != math.MinInt32 {
		t.Errorf("int32 = %d", got)
	}
	if got := Sum([]int64{math.MaxInt64, 1}); got != math.MinInt64 {
		t.Errorf("int64 = %d", got)
	}
	if got := Sum([]int{math.MinInt, -1}); got != math.MaxInt {
		t.Errorf("int = %d", got)
	}
	if got := Sum([]uint8{math.MaxUint8, 1}); got != 0 {
		t.Errorf("uint8 = %d", got)
	}
	if got := Sum([]uint16{math.MaxUint16, 2}); got != 1 {
		t.Errorf("uint16 = %d", got)
	}
	if got := Sum([]uint32{math.MaxUint32, math.MaxUint32}); got != math.MaxUint32-1 {
		t.Errorf("uint32 = %d", got)
	}
	if got := Sum([]uint64{math.MaxUint64, 1}); got != 0 {
		t.Errorf("uint64 = %d", got)
	}
}

// Float totals past the range give an infinity even when later values
// would have brought them back, as a plain loop gives. float32 is summed in
// float64, so its total has no such step in between; see go-findings.
func TestSumPastTheRangeIsAnInfinity(t *testing.T) {
	if got := Sum([]float64{math.MaxFloat64, math.MaxFloat64}); !math.IsInf(got, 1) {
		t.Errorf("Sum(Max, Max) = %v", got)
	}
	if got := Sum([]float64{-math.MaxFloat64, -math.MaxFloat64}); !math.IsInf(got, -1) {
		t.Errorf("Sum(-Max, -Max) = %v", got)
	}
	if got := Sum([]float64{math.MaxFloat64, math.MaxFloat64, -math.MaxFloat64}); !math.IsInf(got, 1) {
		t.Errorf("Sum(Max, Max, -Max) = %v, want +Inf", got)
	}
	if got := Sum([]float64{math.MaxFloat64, 1, -math.MaxFloat64}); got != 1 {
		t.Errorf("Sum(Max, 1, -Max) = %v, want 1: the total stays in range", got)
	}
	if got := Sum([]float32{math.MaxFloat32, math.MaxFloat32}); !math.IsInf(float64(got), 1) {
		t.Errorf("float32 Sum(Max, Max) = %v", got)
	}
	if got := Sum([]float32{-math.MaxFloat32, -math.MaxFloat32}); !math.IsInf(float64(got), -1) {
		t.Errorf("float32 Sum(-Max, -Max) = %v", got)
	}
}

// Values that land exactly on the float rounding boundaries.
func TestSumLargeSmallCancellation(t *testing.T) {
	if got := Sum([]float64{1e308, 1, -1e308}); got != 1 {
		t.Errorf("Sum = %v, want 1", got)
	}
	if got := Sum([]float64{1, 1e100, 1, -1e100}); got != 2 {
		t.Errorf("Sum = %v, want 2", got)
	}
	if got := Sum([]float64{math.SmallestNonzeroFloat64, math.SmallestNonzeroFloat64}); got != 2*math.SmallestNonzeroFloat64 {
		t.Errorf("Sum of two subnormals = %v", got)
	}
}

func TestSumOfADefinedFloatKeepsItsWidth(t *testing.T) {
	// Half of float32's smallest step at 1 survives a sum in float64 and
	// rounds once at the end, the code path picked by the type's size.
	half := float32(math.Nextafter32(1, 2) - 1) // 2^-23
	if got := Sum([]float32{1, half / 2}); got != 1 {
		t.Errorf("float32 tie should round to even: got %v", got)
	}
	if got := Sum([]ratio{1, ratio(half / 2)}); got != 1 {
		t.Errorf("defined float32 tie: got %v", got)
	}
}

func TestSaturatingAtEveryLimit(t *testing.T) {
	if got := SaturatingAdd[int8](math.MaxInt8, 1); got != math.MaxInt8 {
		t.Errorf("int8 add = %d", got)
	}
	if got := SaturatingAdd[int8](math.MinInt8, -1); got != math.MinInt8 {
		t.Errorf("int8 add low = %d", got)
	}
	if got := SaturatingSub[int8](math.MinInt8, 1); got != math.MinInt8 {
		t.Errorf("int8 sub = %d", got)
	}
	if got := SaturatingSub[int8](math.MaxInt8, -1); got != math.MaxInt8 {
		t.Errorf("int8 sub high = %d", got)
	}
	// The minimum is subtracted or added as a value of its own: -MIN has no
	// positive counterpart, the case a sign flip gets wrong.
	if got := SaturatingSub[int8](0, math.MinInt8); got != math.MaxInt8 {
		t.Errorf("0 - MinInt8 = %d", got)
	}
	if got := SaturatingSub[int8](-1, math.MinInt8); got != math.MaxInt8 {
		t.Errorf("-1 - MinInt8 = %d", got)
	}
	if got := SaturatingSub[int8](-2, math.MinInt8); got != 126 {
		t.Errorf("-2 - MinInt8 = %d, want 126", got)
	}
	if got := SaturatingAdd[int64](math.MinInt64, math.MinInt64); got != math.MinInt64 {
		t.Errorf("int64 min + min = %d", got)
	}
	if got := SaturatingSub[int64](math.MaxInt64, math.MinInt64); got != math.MaxInt64 {
		t.Errorf("int64 max - min = %d", got)
	}
	if got := SaturatingSub[int64](math.MinInt64, math.MaxInt64); got != math.MinInt64 {
		t.Errorf("int64 min - max = %d", got)
	}

	// The unsigned arms clamp at 0, where the plain difference would wrap.
	if got := SaturatingSub[uint](0, 1); got != 0 {
		t.Errorf("uint 0-1 = %d", got)
	}
	if got := SaturatingSub[uint64](3, math.MaxUint64); got != 0 {
		t.Errorf("uint64 3-max = %d", got)
	}
	if got := SaturatingSub[uint8](5, 5); got != 0 {
		t.Errorf("uint8 5-5 = %d", got)
	}
	if got := SaturatingAdd[uint64](math.MaxUint64, math.MaxUint64); got != math.MaxUint64 {
		t.Errorf("uint64 max+max = %d", got)
	}
	if got := SaturatingAdd[uint16](math.MaxUint16-1, 2); got != math.MaxUint16 {
		t.Errorf("uint16 near max = %d", got)
	}
	if got := SaturatingAdd[uintptr](^uintptr(0), 1); got != ^uintptr(0) {
		t.Errorf("uintptr = %d", got)
	}
	if got := SaturatingSub[uintptr](0, ^uintptr(0)); got != 0 {
		t.Errorf("uintptr sub = %d", got)
	}
}

// Pow wraps where the type ends.
func TestPowOverflowWraps(t *testing.T) {
	if got := Pow[uint8](2, 8); got != 0 {
		t.Errorf("uint8 2^8 = %d", got)
	}
	if got := Pow[uint8](3, 6); got != 217 { // 729 - 512
		t.Errorf("uint8 3^6 = %d", got)
	}
	if got := Pow[int8](2, 7); got != math.MinInt8 {
		t.Errorf("int8 2^7 = %d", got)
	}
	if got := Pow[int32](2, 31); got != math.MinInt32 {
		t.Errorf("int32 2^31 = %d", got)
	}
	if got := Pow[int64](-2, 63); got != math.MinInt64 {
		t.Errorf("int64 (-2)^63 = %d", got)
	}
	if got := Pow[uint64](2, 64); got != 0 {
		t.Errorf("uint64 2^64 = %d", got)
	}
	if got := Pow[int](0, 0); got != 1 {
		t.Errorf("0^0 = %d", got)
	}
	if got := Pow[int](math.MinInt, 0); got != 1 {
		t.Errorf("MinInt^0 = %d", got)
	}
}

// An exponent no loop could count to: O(log exp) is what makes these end.
func TestPowEnormousExponents(t *testing.T) {
	const huge uint64 = math.MaxUint64
	m := new(big.Int).Lsh(big.NewInt(1), 64)
	want := new(big.Int).Exp(big.NewInt(3), new(big.Int).SetUint64(huge), m).Uint64()
	if got := Pow[uint64](3, huge); got != want {
		t.Errorf("3^(2^64-1) mod 2^64 = %d, want %d", got, want)
	}
	if got := Pow[int64](1, math.MaxInt64); got != 1 {
		t.Errorf("1^MaxInt64 = %d", got)
	}
	if got := Pow[int64](-1, math.MaxInt64); got != -1 {
		t.Errorf("(-1)^MaxInt64 = %d", got)
	}
	if got := Pow[int64](0, math.MaxInt64); got != 0 {
		t.Errorf("0^MaxInt64 = %d", got)
	}
}

// A modulus near the top of the type, where mod^2 does not fit in any
// built-in and a two-word product is the only correct route.
func TestModPowModulusNearTheTop(t *testing.T) {
	big64 := func(v uint64) *big.Int { return new(big.Int).SetUint64(v) }
	moduli := []uint64{math.MaxUint64, math.MaxUint64 - 58 /* 2^64-59, prime */, 1 << 63, (1 << 63) + 1, math.MaxInt64}
	bases := []uint64{0, 1, 2, math.MaxUint64 - 1, math.MaxUint64, 1 << 63}
	exps := []uint64{0, 1, 2, 3, 1000, math.MaxUint32, math.MaxUint64}
	for _, m := range moduli {
		for _, b := range bases {
			for _, e := range exps {
				want := new(big.Int).Exp(big64(b), big64(e), big64(m)).Uint64()
				if got := ModPow(b, e, m); got != want {
					t.Errorf("ModPow(%d, %d, %d) = %d, want %d", b, e, m, got, want)
				}
			}
		}
	}
	for _, m := range []int64{math.MaxInt64, math.MaxInt64 - 24, 1 << 62} {
		for _, b := range []int64{math.MinInt64, -1, 1, math.MaxInt64} {
			want := new(big.Int).Exp(new(big.Int).Mod(big.NewInt(b), big.NewInt(m)), big.NewInt(math.MaxInt64), big.NewInt(m)).Int64()
			if got := ModPow(b, math.MaxInt64, m); got != want {
				t.Errorf("ModPow(%d, MaxInt64, %d) = %d, want %d", b, m, got, want)
			}
		}
	}
	if got := ModPow(uintptr(2), uintptr(10), ^uintptr(0)); got != 1024 {
		t.Errorf("uintptr ModPow = %d", got)
	}
}

func TestModPowTopOfNarrowTypes(t *testing.T) {
	// The residues near a narrow modulus: the product is taken in the widest
	// type and is reduced before it is narrowed back.
	if got := ModPow[uint8](255, 255, 255); got != 0 {
		t.Errorf("uint8 = %d", got)
	}
	if got := ModPow[uint8](254, 255, 255); got != 254 { // (-1)^255 mod 255
		t.Errorf("uint8 = %d", got)
	}
	if got := ModPow[int8](-128, 127, 127); got != 126 { // -128 ≡ 126 ≡ -1 (mod 127); (-1)^127 = -1 ≡ 126
		t.Errorf("int8 = %d", got)
	}
	if got := ModPow[int16](math.MinInt16, 3, math.MaxInt16); got != ModPow[int16](math.MaxInt16-1, 3, math.MaxInt16) {
		t.Errorf("int16 residues of the minimum disagree: %d", got)
	}
}

// Modulus 1: every input gives 0, the exponent-0 case included.
func TestModPowModulusOne(t *testing.T) {
	for _, base := range []int{-5, 0, 1, 5, math.MaxInt} {
		for _, exp := range []int{0, 1, 3} {
			if got := ModPow(base, exp, 1); got != 0 {
				t.Errorf("ModPow(%d, %d, 1) = %d", base, exp, got)
			}
		}
	}
}

// Gcd and Lcm at the signed minimum: never a division trap, and the sign
// rule of the doc's table.
func TestGcdLcmSignedMinimum(t *testing.T) {
	if got := Gcd([]int8{math.MinInt8, -1}); got != 1 {
		t.Errorf("Gcd(min, -1) = %d", got)
	}
	if got := Gcd([]int8{math.MinInt8}); got != math.MinInt8 {
		t.Errorf("Gcd(min) = %d, want the minimum to keep its own value", got)
	}
	if got := Gcd([]int8{math.MinInt8, math.MinInt8}); got != math.MinInt8 {
		t.Errorf("Gcd(min, min) = %d", got)
	}
	if got := Gcd([]int8{0, math.MinInt8}); got != math.MinInt8 {
		t.Errorf("Gcd(0, min) = %d", got)
	}
	if got := Gcd([]int8{math.MinInt8, 2}); got != 2 {
		t.Errorf("Gcd(min, 2) = %d", got)
	}
	if got := Gcd([]int64{math.MinInt64, -1}); got != 1 {
		t.Errorf("Gcd(min64, -1) = %d", got)
	}
	if got := Lcm([]int8{math.MinInt8}); got != math.MinInt8 {
		t.Errorf("Lcm(min) = %d", got)
	}
	if got := Lcm([]int64{math.MinInt64, -1}); got != math.MinInt64 {
		t.Errorf("Lcm(min64, -1) = %d", got)
	}
	if got := Lcm([]int8{math.MinInt8, 0}); got != 0 {
		t.Errorf("Lcm(min, 0) = %d", got)
	}
	if got := Lcm([]int{-4, 6}); got != 12 {
		t.Errorf("Lcm(-4, 6) = %d", got)
	}
	if got := Gcd([]int{-4, 6}); got != 2 {
		t.Errorf("Gcd(-4, 6) = %d", got)
	}
}

// Divide before multiplying: an lcm the type holds never overflows on the
// way, even when the plain product a*b would.
func TestLcmHoldsWhatFitsWithoutOverflowOnTheWay(t *testing.T) {
	if got := Lcm([]int64{1 << 62, 1 << 62}); got != 1<<62 {
		t.Errorf("Lcm(2^62, 2^62) = %d", got)
	}
	if got := Lcm([]int32{1 << 30, 1 << 20}); got != 1<<30 {
		t.Errorf("Lcm(2^30, 2^20) = %d", got)
	}
	if got := Lcm([]uint64{1 << 63, 1 << 62}); got != 1<<63 {
		t.Errorf("uint64 Lcm = %d", got)
	}
}

// Gcd's result is the fold's, stopped at 1 without changing the answer:
// nothing after a 1 can move the result, and the values before it still ran.
func TestGcdStoppingAtOneGivesTheSameAnswer(t *testing.T) {
	long := append([]int{2, 3}, slices.Repeat([]int{math.MaxInt}, 1000)...)
	if got := Gcd(long); got != 1 {
		t.Errorf("Gcd = %d", got)
	}
	if got := Gcd([]int{4, 6, 8}); got != 2 {
		t.Errorf("Gcd = %d", got)
	}
}
