package morfoio

import (
	"math"
	"testing"
)

// What a numeric token may be (docs/modules/io-input.md): for an integer an
// optional sign and decimal digits, and no '-' for an unsigned type; for a
// float decimal digits with an optional fraction and exponent, or inf,
// infinity or nan in any case. fmt.Fscan read "010" as 8, refused "08", and
// took "0x10", "0b11", "1_000" and "1p3".

type count uint16

func TestAnIntegerTokenIsASignAndDecimalDigits(t *testing.T) {
	for token, want := range map[string]int{
		"10": 10, "+5": 5, "-5": -5, "-0": 0, "010": 10, "08": 8, "0009": 9,
	} {
		if got, ok := parseInto[int](t, token); !ok || got != want {
			t.Errorf("int %q = %d, %v; want %d", token, got, ok, want)
		}
		if got, ok := parseInto[int64](t, token); !ok || got != int64(want) {
			t.Errorf("int64 %q = %d, %v; want %d", token, got, ok, want)
		}
	}
	for _, token := range []string{
		"0x10", "0b11", "0o17", "1_000", "1e3", "12abc", "5.0", "--5", "+-5", "+", "-", "1,5", "٣", "0x", "1__0",
	} {
		if got, ok := parseInto[int](t, token); ok {
			t.Errorf("int %q = %d; want a panic", token, got)
		}
		if got, ok := parseInto[uint](t, token); ok {
			t.Errorf("uint %q = %d; want a panic", token, got)
		}
	}
	if got, ok := parseInto[int32](t, "2147483647"); !ok || got != math.MaxInt32 {
		t.Errorf("int32 max = %d, %v", got, ok)
	}
	if got, ok := parseInto[int32](t, "2147483648"); ok {
		t.Errorf("int32 past the range = %d", got)
	}
	if got, ok := parseInto[int8](t, "-129"); ok {
		t.Errorf("int8 past the range = %d", got)
	}
	if got, ok := parseInto[int64](t, "9223372036854775808"); ok {
		t.Errorf("int64 past the range = %d", got)
	}
}

func TestAnUnsignedTokenTakesNoMinus(t *testing.T) {
	if got, ok := parseInto[uint32](t, "4294967295"); !ok || got != math.MaxUint32 {
		t.Errorf("uint32 max = %d, %v", got, ok)
	}
	if got, ok := parseInto[uint](t, "+5"); !ok || got != 5 {
		t.Errorf("uint +5 = %d, %v", got, ok)
	}
	if got, ok := parseInto[count](t, "010"); !ok || got != 10 {
		t.Errorf("a named uint16 010 = %d, %v", got, ok)
	}
	for _, token := range []string{"-1", "-0", "4294967296", "++5"} {
		if got, ok := parseInto[uint32](t, token); ok {
			t.Errorf("uint32 %q = %d; want a panic", token, got)
		}
	}
}

func TestAFloatTokenIsDecimal(t *testing.T) {
	for token, want := range map[string]float64{
		"1.5": 1.5, "+1.5": 1.5, "-1.5": -1.5, ".5": 0.5, "5.": 5, "5": 5, "1e3": 1000, "1E+3": 1000,
		"+.5e-1": 0.05, "010.50": 10.5, "1e-2": 0.01,
	} {
		if got, ok := parseInto[float64](t, token); !ok || got != want {
			t.Errorf("float64 %q = %v, %v; want %v", token, got, ok, want)
		}
		if got, ok := parseInto[float32](t, token); !ok || got != float32(want) {
			t.Errorf("float32 %q = %v, %v; want %v", token, got, ok, want)
		}
		if got, ok := parseInto[celsius](t, token); !ok || got != celsius(want) {
			t.Errorf("a named float64 %q = %v, %v; want %v", token, got, ok, want)
		}
	}
	for _, token := range []string{
		"0x10", "0x1p3", "0x1p-2", "1p3", "1e", "1e+", "e5", ".", "+", "-", "+.", "1_000.5", "1,5", "1.5f", "1d",
		"1.5abc", "1.5.2", "--1", "١.٥",
	} {
		if got, ok := parseInto[float64](t, token); ok {
			t.Errorf("float64 %q = %v; want a panic", token, got)
		}
		if got, ok := parseInto[float32](t, token); ok {
			t.Errorf("float32 %q = %v; want a panic", token, got)
		}
	}
}

func TestInfInfinityAndNanInAnyCase(t *testing.T) {
	for _, token := range []string{"inf", "Infinity", "+Inf", "INF", "infinity", "+INFINITY"} {
		if got, ok := parseInto[float64](t, token); !ok || !math.IsInf(got, 1) {
			t.Errorf("float64 %q = %v, %v", token, got, ok)
		}
		if got, ok := parseInto[float32](t, token); !ok || !math.IsInf(float64(got), 1) {
			t.Errorf("float32 %q = %v, %v", token, got, ok)
		}
	}
	for _, token := range []string{"-inf", "-Infinity", "-INF"} {
		if got, ok := parseInto[float64](t, token); !ok || !math.IsInf(got, -1) {
			t.Errorf("float64 %q = %v, %v", token, got, ok)
		}
	}
	// strconv.ParseFloat takes no sign before "nan"; C and C++ write "-nan".
	for _, token := range []string{"nan", "NaN", "NAN", "+nan", "-nan"} {
		if got, ok := parseInto[float64](t, token); !ok || !math.IsNaN(got) {
			t.Errorf("float64 %q = %v, %v", token, got, ok)
		}
		if got, ok := parseInto[float32](t, token); !ok || got == got {
			t.Errorf("float32 %q = %v, %v", token, got, ok)
		}
	}
	for _, token := range []string{
		"nan(abc)", "nan()", "nanx", "na", "in", "infinit", "infinityx", "i", "n", "++inf", "inf.", "1inf",
	} {
		if got, ok := parseInto[float64](t, token); ok {
			t.Errorf("float64 %q = %v; want a panic", token, got)
		}
	}
}

// A number past the largest value is out of range, as an integer is; one
// under the smallest rounds to a subnormal or to zero.
func TestAFloatPastTheLargestIsRefusedAndUnderTheSmallestRounds(t *testing.T) {
	for _, token := range []string{"1e400", "-1e400", "1.8e308"} {
		if got, ok := parseInto[float64](t, token); ok {
			t.Errorf("float64 %q = %v; want a panic", token, got)
		}
	}
	for _, token := range []string{"1e39", "-3.5e38"} {
		if got, ok := parseInto[float32](t, token); ok {
			t.Errorf("float32 %q = %v; want a panic", token, got)
		}
	}
	for token, want := range map[string]float64{
		"1e-400": 0, "5e-324": math.SmallestNonzeroFloat64, "2e-310": 2e-310,
		"1.7976931348623157e308": math.MaxFloat64,
	} {
		if got, ok := parseInto[float64](t, token); !ok || got != want {
			t.Errorf("float64 %q = %v, %v; want %v", token, got, ok, want)
		}
	}
	if got, ok := parseInto[float64](t, "-1e-400"); !ok || got != 0 || !math.Signbit(got) {
		t.Errorf("float64 -1e-400 = %v, %v; want -0", got, ok)
	}
	if got, ok := parseInto[float32](t, "1e-45"); !ok || got != math.SmallestNonzeroFloat32 {
		t.Errorf("float32 1e-45 = %v, %v", got, ok)
	}
	if got, ok := parseInto[float32](t, "1e-46"); !ok || got != 0 {
		t.Errorf("float32 1e-46 = %v, %v", got, ok)
	}
}

// What Println writes, Read reads.
func TestWhatTextWritesIsParsedBack(t *testing.T) {
	for _, want := range []float64{
		math.SmallestNonzeroFloat64, math.MaxFloat64, 0.1, math.Copysign(0, -1), math.Inf(1), math.Inf(-1), 1e23,
	} {
		token := text(want)
		if got, ok := parseInto[float64](t, token); !ok || math.Float64bits(got) != math.Float64bits(want) {
			t.Errorf("float64 %q = %v, %v; want %v", token, got, ok, want)
		}
	}
	if got, ok := parseInto[float64](t, text(math.NaN())); !ok || !math.IsNaN(got) {
		t.Errorf("float64 NaN = %v, %v", got, ok)
	}
}
