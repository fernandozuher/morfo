package morfomath

import (
	"cmp"
	"fmt"
	"iter"
	"maps"
	"math"
	"math/big"
	"math/rand/v2"
	"reflect"
	"slices"
	"strings"
	"testing"
)

// Every instantiation of every function, against references built on
// math/big: the true answer in unbounded arithmetic, then reduced or clamped
// to the type by a few lines written here and not by the code under test.

type (
	meters  int32
	counts  uint16
	celsius float64
	ratio   float32
	offset  int64
	bytes_  uint8
)

type signedInteger interface {
	~int | ~int8 | ~int16 | ~int32 | ~int64
}

func widthOf[T Integer]() (bits uint, signed bool) {
	rt := reflect.TypeFor[T]()
	switch rt.Kind() {
	case reflect.Int, reflect.Int8, reflect.Int16, reflect.Int32, reflect.Int64:
		return uint(rt.Bits()), true
	}
	return uint(rt.Bits()), false
}

func bigOf[T Integer](v T) *big.Int {
	rv := reflect.ValueOf(v)
	if rv.CanInt() {
		return big.NewInt(rv.Int())
	}
	return new(big.Int).SetUint64(rv.Uint())
}

func limitsOf[T Integer]() (low, high *big.Int) {
	bits, signed := widthOf[T]()
	one := big.NewInt(1)
	if signed {
		half := new(big.Int).Lsh(one, bits-1)
		return new(big.Int).Neg(half), new(big.Int).Sub(half, one)
	}
	return big.NewInt(0), new(big.Int).Sub(new(big.Int).Lsh(one, bits), one)
}

// wrap is x reduced modulo the type's own width, Go's defined overflow.
func wrap[T Integer](x *big.Int) T {
	bits, signed := widthOf[T]()
	m := new(big.Int).Lsh(big.NewInt(1), bits)
	r := new(big.Int).Mod(x, m)
	if signed {
		if r.Bit(int(bits-1)) == 1 {
			r.Sub(r, m)
		}
		return T(r.Int64())
	}
	return T(r.Uint64())
}

func clamp[T Integer](x *big.Int) T {
	low, high := limitsOf[T]()
	switch {
	case x.Cmp(high) > 0:
		return wrap[T](high)
	case x.Cmp(low) < 0:
		return wrap[T](low)
	}
	return wrap[T](x)
}

// edges is each value a boundary is likeliest near, without duplicates.
func edges[T Integer]() []T {
	low, high := limitsOf[T]()
	one := big.NewInt(1)
	var out []T
	seen := map[string]bool{}
	add := func(x *big.Int) {
		if x.Cmp(low) >= 0 && x.Cmp(high) <= 0 && !seen[x.String()] {
			seen[x.String()] = true
			out = append(out, wrap[T](x))
		}
	}
	for _, v := range []int64{-7, -3, -2, -1, 0, 1, 2, 3, 7, 10, 64} {
		add(big.NewInt(v))
	}
	add(low)
	add(new(big.Int).Add(low, one))
	add(new(big.Int).Quo(low, big.NewInt(2)))
	add(high)
	add(new(big.Int).Sub(high, one))
	add(new(big.Int).Quo(high, big.NewInt(2)))
	return out
}

func absBig(x *big.Int) *big.Int { return new(big.Int).Abs(x) }

func gcdRef[T Integer](a, b T) T {
	return wrap[T](new(big.Int).GCD(nil, nil, absBig(bigOf(a)), absBig(bigOf(b))))
}

// lcmRef is the true lcm, which leaves the type by wrapping, and is then
// made non-negative: the table in math.md asks for both.
func lcmRef[T Integer](a, b T) T {
	if a == 0 || b == 0 {
		return 0
	}
	ba, bb := absBig(bigOf(a)), absBig(bigOf(b))
	g := new(big.Int).GCD(nil, nil, ba, bb)
	r := wrap[T](new(big.Int).Div(new(big.Int).Mul(ba, bb), g))
	if r < 0 {
		return wrap[T](new(big.Int).Neg(bigOf(r)))
	}
	return r
}

func powRef[T Integer](a, e T) T {
	bits, _ := widthOf[T]()
	m := new(big.Int).Lsh(big.NewInt(1), bits)
	base := new(big.Int).Mod(bigOf(a), m)
	return wrap[T](new(big.Int).Exp(base, bigOf(e), m))
}

func modPowRef[T Integer](a, e, m T) T {
	mb := bigOf(m)
	base := new(big.Int).Mod(bigOf(a), mb)
	return wrap[T](new(big.Int).Exp(base, bigOf(e), mb))
}

func checkInteger[T Integer](t *testing.T) {
	t.Helper()
	samples := edges[T]()
	for _, a := range samples {
		for _, b := range samples {
			ba, bb := bigOf(a), bigOf(b)
			sum := new(big.Int).Add(ba, bb)
			diff := new(big.Int).Sub(ba, bb)

			if got, want := Sum([]T{a, b}), wrap[T](sum); got != want {
				t.Errorf("Sum(%d, %d) = %d, want %d", a, b, got, want)
			}
			if got, want := SumSeq(slices.Values([]T{a, b})), wrap[T](sum); got != want {
				t.Errorf("SumSeq(%d, %d) = %d, want %d", a, b, got, want)
			}
			if got, want := SaturatingAdd(a, b), clamp[T](sum); got != want {
				t.Errorf("SaturatingAdd(%d, %d) = %d, want %d", a, b, got, want)
			}
			if got, want := SaturatingSub(a, b), clamp[T](diff); got != want {
				t.Errorf("SaturatingSub(%d, %d) = %d, want %d", a, b, got, want)
			}
			if got, want := Gcd([]T{a, b}), gcdRef(a, b); got != want {
				t.Errorf("Gcd(%d, %d) = %d, want %d", a, b, got, want)
			}
			if got, want := Lcm([]T{a, b}), lcmRef(a, b); got != want {
				t.Errorf("Lcm(%d, %d) = %d, want %d", a, b, got, want)
			}
			if b >= 0 {
				if got, want := Pow(a, b), powRef(a, b); got != want {
					t.Errorf("Pow(%d, %d) = %d, want %d", a, b, got, want)
				}
			}
			for _, m := range samples {
				if b >= 0 && m >= 1 {
					if got, want := ModPow(a, b, m), modPowRef(a, b, m); got != want {
						t.Errorf("ModPow(%d, %d, %d) = %d, want %d", a, b, m, got, want)
					}
				}
			}
			lo, hi := MinMax([]T{a, b})
			if want := min(a, b); lo != want {
				t.Errorf("MinMax(%d, %d) lo = %d", a, b, lo)
			}
			if want := max(a, b); hi != want {
				t.Errorf("MinMax(%d, %d) hi = %d", a, b, hi)
			}
		}
		if got, want := Sign(a), bigOf(a).Sign(); got != want {
			t.Errorf("Sign(%d) = %d, want %d", a, got, want)
		}
	}

	if got := Sum[T](nil); got != 0 {
		t.Errorf("Sum(nil) = %d", got)
	}
	if got := SumSeq(slices.Values[[]T](nil)); got != 0 {
		t.Errorf("SumSeq(empty) = %d", got)
	}
	if got := Gcd[T](nil); got != 0 {
		t.Errorf("Gcd(nil) = %d", got)
	}
	if got := Lcm[T](nil); got != 1 {
		t.Errorf("Lcm(nil) = %d", got)
	}
	if got := MaxSeq(slices.Values(samples)); bigOf(got).Cmp(maxBig(samples)) != 0 {
		t.Errorf("MaxSeq = %d", got)
	}
	if got := MinSeq(slices.Values(samples)); bigOf(got).Cmp(minBig(samples)) != 0 {
		t.Errorf("MinSeq = %d", got)
	}

	// Folds of more than two, which keep wrapping and taking the gcd step by step.
	acc, lcmAcc := T(0), T(1)
	for _, v := range samples {
		acc, lcmAcc = gcdRef(acc, v), lcmRef(lcmAcc, v)
	}
	if got := Gcd(samples); got != acc {
		t.Errorf("Gcd(all) = %d, want %d", got, acc)
	}
	if got := Lcm(samples); got != lcmAcc {
		t.Errorf("Lcm(all) = %d, want %d", got, lcmAcc)
	}
}

func maxBig[T Integer](vs []T) *big.Int {
	out := bigOf(vs[0])
	for _, v := range vs[1:] {
		if b := bigOf(v); b.Cmp(out) > 0 {
			out = b
		}
	}
	return out
}

func minBig[T Integer](vs []T) *big.Int {
	out := bigOf(vs[0])
	for _, v := range vs[1:] {
		if b := bigOf(v); b.Cmp(out) < 0 {
			out = b
		}
	}
	return out
}

func TestEveryIntegerWidth(t *testing.T) {
	t.Run("int", checkInteger[int])
	t.Run("int8", checkInteger[int8])
	t.Run("int16", checkInteger[int16])
	t.Run("int32", checkInteger[int32])
	t.Run("int64", checkInteger[int64])
	t.Run("uint", checkInteger[uint])
	t.Run("uint8", checkInteger[uint8])
	t.Run("uint16", checkInteger[uint16])
	t.Run("uint32", checkInteger[uint32])
	t.Run("uint64", checkInteger[uint64])
	t.Run("uintptr", checkInteger[uintptr])
	t.Run("meters", checkInteger[meters])
	t.Run("counts", checkInteger[counts])
	t.Run("offset", checkInteger[offset])
	t.Run("bytes_", checkInteger[bytes_])
}

func checkAbs[T signedInteger](t *testing.T) {
	t.Helper()
	low, _ := limitsOf[T]()
	minimum := wrap[T](low)
	if got := Abs(minimum); got != minimum {
		t.Errorf("Abs(minimum %d) = %d, want the wrap to itself", minimum, got)
	}
	if got := Abs(minimum + 1); got != -(minimum + 1) {
		t.Errorf("Abs(minimum+1) = %d", got)
	}
	for _, v := range edges[T]() {
		if v != minimum {
			want := wrap[T](absBig(bigOf(v)))
			if got := Abs(v); got != want {
				t.Errorf("Abs(%d) = %d, want %d", v, got, want)
			}
		}
	}
	if got := Abs(T(0)); got != 0 {
		t.Errorf("Abs(0) = %d", got)
	}
}

func TestAbsEverySignedWidth(t *testing.T) {
	t.Run("int", checkAbs[int])
	t.Run("int8", checkAbs[int8])
	t.Run("int16", checkAbs[int16])
	t.Run("int32", checkAbs[int32])
	t.Run("int64", checkAbs[int64])
	t.Run("meters", checkAbs[meters])
	t.Run("offset", checkAbs[offset])
}

func checkFloat[T ~float32 | ~float64](t *testing.T) {
	t.Helper()
	nan, posInf, negInf := T(math.NaN()), T(math.Inf(1)), T(math.Inf(-1))
	negZero := T(math.Copysign(0, -1))

	if !math.IsNaN(float64(Abs(nan))) {
		t.Errorf("Abs(NaN) = %v", Abs(nan))
	}
	if got := Abs(negZero); !math.Signbit(float64(got)) || got != 0 {
		t.Errorf("Abs(-0) lost its sign: %v", got)
	}
	if got := Abs(T(-1.5)); got != 1.5 {
		t.Errorf("Abs(-1.5) = %v", got)
	}
	if got := Abs(negInf); got != posInf {
		t.Errorf("Abs(-Inf) = %v", got)
	}

	if got := Sign(negZero); got != 0 {
		t.Errorf("Sign(-0) = %d", got)
	}
	if got := Sign(T(0)); got != 0 {
		t.Errorf("Sign(0) = %d", got)
	}
	if got := Sign(nan); got != 0 {
		t.Errorf("Sign(NaN) = %d", got)
	}
	if got := Sign(posInf); got != 1 {
		t.Errorf("Sign(+Inf) = %d", got)
	}
	if got := Sign(negInf); got != -1 {
		t.Errorf("Sign(-Inf) = %d", got)
	}
	if got := Sign(T(-1e-30)); got != -1 {
		t.Errorf("Sign(small negative) = %d", got)
	}

	// The specials of Sum: the answer a plain loop gives.
	for _, fold := range []struct {
		name string
		sum  func([]T) T
	}{{"Sum", Sum[T]}, {"SumSeq", func(v []T) T { return SumSeq(slices.Values(v)) }}} {
		if got := fold.sum(nil); got != 0 {
			t.Errorf("%s(nil) = %v", fold.name, got)
		}
		if got := fold.sum([]T{posInf, 1, -1}); got != posInf {
			t.Errorf("%s(+Inf, 1, -1) = %v", fold.name, got)
		}
		if got := fold.sum([]T{1, negInf}); got != negInf {
			t.Errorf("%s(1, -Inf) = %v", fold.name, got)
		}
		if got := fold.sum([]T{posInf, negInf}); !math.IsNaN(float64(got)) {
			t.Errorf("%s(+Inf, -Inf) = %v, want NaN", fold.name, got)
		}
		if got := fold.sum([]T{1, nan, 2}); !math.IsNaN(float64(got)) {
			t.Errorf("%s(1, NaN, 2) = %v, want NaN", fold.name, got)
		}
		if got := fold.sum([]T{nan, posInf}); !math.IsNaN(float64(got)) {
			t.Errorf("%s(NaN, +Inf) = %v, want NaN", fold.name, got)
		}
	}

	// Sets of values where a plain loop loses bits and the exact fold does not.
	if got := Sum([]T{1, T(1e-30), -1}); got != T(1e-30) {
		t.Errorf("Sum(1, 1e-30, -1) = %v", got)
	}
	if got := SumSeq(slices.Values([]T{1, T(1e-30), -1})); got != T(1e-30) {
		t.Errorf("SumSeq(1, 1e-30, -1) = %v", got)
	}

	// MaxSeq and MinSeq: a NaN anywhere propagates.
	for _, input := range [][]T{{nan, 1, 2}, {1, nan, 2}, {1, 2, nan}, {nan}} {
		if got := MaxSeq(slices.Values(input)); !math.IsNaN(float64(got)) {
			t.Errorf("MaxSeq(%v) = %v, want NaN", input, got)
		}
		if got := MinSeq(slices.Values(input)); !math.IsNaN(float64(got)) {
			t.Errorf("MinSeq(%v) = %v, want NaN", input, got)
		}
	}
	if got := MaxSeq(slices.Values([]T{negInf, 1.5, -2, posInf})); got != posInf {
		t.Errorf("MaxSeq = %v", got)
	}
	if got := MinSeq(slices.Values([]T{posInf, 1.5, -2, negInf})); got != negInf {
		t.Errorf("MinSeq = %v", got)
	}
	if got := MaxSeq(slices.Values([]T{-1.5})); got != -1.5 {
		t.Errorf("MaxSeq(one) = %v", got)
	}

	// MinMax: a NaN anywhere propagates to both, the two zeroes keep the first.
	for _, input := range [][]T{{nan, 1}, {1, nan}, {1, nan, 2}} {
		lo, hi := MinMax(input)
		if !math.IsNaN(float64(lo)) || !math.IsNaN(float64(hi)) {
			t.Errorf("MinMax(%v) = %v, %v, want NaN", input, lo, hi)
		}
	}
	lo, hi := MinMax([]T{0, negZero})
	if math.Signbit(float64(lo)) || math.Signbit(float64(hi)) {
		t.Errorf("MinMax(0, -0) = %v, %v, want +0 for both", lo, hi)
	}
	lo, hi = MinMax([]T{negZero, 0})
	if !math.Signbit(float64(lo)) || !math.Signbit(float64(hi)) {
		t.Errorf("MinMax(-0, 0) = %v, %v, want -0 for both", lo, hi)
	}
}

func TestEveryFloatType(t *testing.T) {
	t.Run("float32", checkFloat[float32])
	t.Run("float64", checkFloat[float64])
	t.Run("celsius", checkFloat[celsius])
	t.Run("ratio", checkFloat[ratio])
}

// Abs of a float does not normalize a zero; math.Abs does, which is the
// documented difference.
func TestAbsNegativeZeroStaysUnlikeMathAbs(t *testing.T) {
	negZero := math.Copysign(0, -1)
	if math.Signbit(math.Abs(negZero)) {
		t.Skip("math.Abs no longer clears the sign; the comparison below has lost its point")
	}
	if !math.Signbit(Abs(negZero)) {
		t.Errorf("Abs(-0) = %v, want -0", Abs(negZero))
	}
}

// Sum and SumSeq against exact rational arithmetic, for float64 and for
// float32, whose single rounding is its own code path.
func TestFloatSumsAgainstExactArithmetic(t *testing.T) {
	const seed = 20261109
	r := rand.New(rand.NewPCG(seed, seed))
	scale := []float64{1e-30, 1e-5, 1, 1e5, 1e30}
	for trial := range 2000 {
		n := r.IntN(12)
		f64 := make([]float64, n)
		f32 := make([]float32, n)
		exact64, exact32 := new(big.Rat), new(big.Rat)
		for i := range n {
			v := (r.Float64() - 0.5) * scale[r.IntN(len(scale))]
			f64[i], f32[i] = v, float32(v)
			exact64.Add(exact64, new(big.Rat).SetFloat64(f64[i]))
			exact32.Add(exact32, new(big.Rat).SetFloat64(float64(f32[i])))
		}
		want64, _ := exact64.Float64()
		want32, _ := exact32.Float32()
		if got := Sum(f64); got != want64 {
			t.Fatalf("seed %d trial %d: Sum(%v) = %v, want %v", seed, trial, f64, got, want64)
		}
		if got := SumSeq(slices.Values(f64)); got != want64 {
			t.Fatalf("seed %d trial %d: SumSeq(%v) = %v, want %v", seed, trial, f64, got, want64)
		}
		if got := Sum(f32); got != want32 {
			t.Fatalf("seed %d trial %d: Sum(float32 %v) = %v, want %v", seed, trial, f32, got, want32)
		}
		if got := SumSeq(slices.Values(f32)); got != want32 {
			t.Fatalf("seed %d trial %d: SumSeq(float32 %v) = %v, want %v", seed, trial, f32, got, want32)
		}
	}
}

// MaxSeq and MinSeq over each ordered element kind, with a source that is
// not a slice.
func checkExtremes[T cmp.Ordered](t *testing.T, low, mid, high T) {
	t.Helper()
	m := map[string]T{"a": mid, "b": high, "c": low}
	if got := MaxSeq(maps.Values(m)); got != high {
		t.Errorf("MaxSeq(map) = %v, want %v", got, high)
	}
	if got := MinSeq(maps.Values(m)); got != low {
		t.Errorf("MinSeq(map) = %v, want %v", got, low)
	}
	if lo, hi := MinMax([]T{mid, high, low}); lo != low || hi != high {
		t.Errorf("MinMax = %v, %v", lo, hi)
	}
}

func TestMaxSeqMinSeqOrderedTypes(t *testing.T) {
	checkExtremes[int](t, math.MinInt, 0, math.MaxInt)
	checkExtremes[int8](t, math.MinInt8, 0, math.MaxInt8)
	checkExtremes[int16](t, math.MinInt16, 0, math.MaxInt16)
	checkExtremes[int32](t, math.MinInt32, 0, math.MaxInt32)
	checkExtremes[int64](t, math.MinInt64, 0, math.MaxInt64)
	checkExtremes[uint](t, 0, 1, math.MaxUint)
	checkExtremes[uint8](t, 0, 1, math.MaxUint8)
	checkExtremes[uint16](t, 0, 1, math.MaxUint16)
	checkExtremes[uint32](t, 0, 1, math.MaxUint32)
	checkExtremes[uint64](t, 0, 1, math.MaxUint64)
	checkExtremes[uintptr](t, 0, 1, ^uintptr(0))
	checkExtremes[float32](t, -math.MaxFloat32, 0, math.MaxFloat32)
	checkExtremes[float64](t, -math.MaxFloat64, 0, math.MaxFloat64)
	checkExtremes[string](t, "", "a", "é")
	checkExtremes[meters](t, -1, 0, 1)
}

func TestSeqExtremesPanicOnEmpty(t *testing.T) {
	for name, call := range map[string]func(){
		"MaxSeq":         func() { MaxSeq(slices.Values[[]int](nil)) },
		"MinSeq":         func() { MinSeq(slices.Values[[]int](nil)) },
		"MaxSeq float32": func() { MaxSeq(slices.Values[[]float32](nil)) },
		"MinSeq string":  func() { MinSeq(slices.Values[[]string](nil)) },
		"MinMax":         func() { MinMax[[]int](nil) },
		"MinMax empty":   func() { MinMax([]string{}) },
	} {
		t.Run(name, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Errorf("%s did not panic", name)
				}
			}()
			call()
		})
	}
}

// The sequence is walked once and to the end, in the order it yields.
func TestSeqFoldsWalkOnce(t *testing.T) {
	for name, fold := range map[string]func(iter.Seq[int]) int{
		"SumSeq": SumSeq[int],
		"MaxSeq": MaxSeq[int],
		"MinSeq": MinSeq[int],
	} {
		t.Run(name, func(t *testing.T) {
			walks, yielded := 0, 0
			fold(func(yield func(int) bool) {
				walks++
				for i := range 100 {
					yielded++
					if !yield(i) {
						return
					}
				}
			})
			if walks != 1 || yielded != 100 {
				t.Errorf("walks = %d, yielded = %d", walks, yielded)
			}
		})
	}
}

func panics(f func()) (text string, did bool) {
	defer func() {
		if r := recover(); r != nil {
			text, did = fmt.Sprint(r), true
		}
	}()
	f()
	return "", false
}

func checkPreconditions[T signedInteger](t *testing.T) {
	t.Helper()
	low, _ := limitsOf[T]()
	minimum := wrap[T](low)
	for name, call := range map[string]func(){
		"Pow, -1":         func() { Pow(T(2), T(-1)) },
		"Pow, minimum":    func() { Pow(T(2), minimum) },
		"ModPow, exp -1":  func() { ModPow(T(2), T(-1), T(5)) },
		"ModPow, exp min": func() { ModPow(T(2), minimum, T(5)) },
		"ModPow, mod 0":   func() { ModPow(T(2), T(1), T(0)) },
		"ModPow, mod -1":  func() { ModPow(T(2), T(1), T(-1)) },
		"ModPow, mod min": func() { ModPow(T(2), T(1), minimum) },
	} {
		if text, did := panics(call); !did {
			t.Errorf("%s did not panic", name)
		} else if !strings.Contains(text, "morfomath") {
			t.Errorf("%s panicked with %q, not the library's message", name, text)
		}
	}
}

func TestPreconditionsPanicEverySignedWidth(t *testing.T) {
	t.Run("int", checkPreconditions[int])
	t.Run("int8", checkPreconditions[int8])
	t.Run("int16", checkPreconditions[int16])
	t.Run("int32", checkPreconditions[int32])
	t.Run("int64", checkPreconditions[int64])
	t.Run("meters", checkPreconditions[meters])
}

func checkUnsignedModulus[T Integer](t *testing.T) {
	t.Helper()
	if text, did := panics(func() { ModPow(T(2), T(1), T(0)) }); !did {
		t.Error("ModPow(mod 0) did not panic")
	} else if !strings.Contains(text, "morfomath") {
		t.Errorf("ModPow(mod 0) panicked with %q", text)
	}
}

func TestModPowZeroModulusPanicsUnsigned(t *testing.T) {
	t.Run("uint", checkUnsignedModulus[uint])
	t.Run("uint8", checkUnsignedModulus[uint8])
	t.Run("uint16", checkUnsignedModulus[uint16])
	t.Run("uint32", checkUnsignedModulus[uint32])
	t.Run("uint64", checkUnsignedModulus[uint64])
	t.Run("uintptr", checkUnsignedModulus[uintptr])
}
