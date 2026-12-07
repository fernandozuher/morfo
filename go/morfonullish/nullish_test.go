package morfonullish

import (
	"math"
	"testing"
)

// OrIfNil and OrIfFalsy: docs/modules/nullish.md.

type (
	meters int32
	word   string
	ratio  float64
	flag   bool
	box    struct{ value int }
	ints   [2]int
	opaque interface{ opaque() }
)

// The shape of a test over every element type: the zero, two distinct
// non-zero values, and the expectations they imply.
func checkFalsy[T comparable](t *testing.T, zero, one, two T) {
	t.Helper()
	if got := OrIfFalsy(zero, one); got != one {
		t.Errorf("OrIfFalsy(zero, one) = %v, want %v", got, one)
	}
	if got := OrIfFalsy(one, two); got != one {
		t.Errorf("OrIfFalsy(one, two) = %v, want %v", got, one)
	}
	if got := OrIfFalsy(zero, two, one); got != two {
		t.Errorf("OrIfFalsy(zero, two, one) = %v, want %v", got, two)
	}
	if got := OrIfFalsy(zero, zero); got != zero {
		t.Errorf("OrIfFalsy(zero, zero) = %v, want %v", got, zero)
	}
	if got := OrIfFalsy[T](); got != zero {
		t.Errorf("OrIfFalsy() = %v, want %v", got, zero)
	}
	if got := OrIfFalsy[T](nil...); got != zero {
		t.Errorf("OrIfFalsy(nil...) = %v, want %v", got, zero)
	}
	if got := OrIfFalsy(one); got != one {
		t.Errorf("OrIfFalsy(one) = %v, want %v", got, one)
	}
	if got := OrIfFalsy(zero); got != zero {
		t.Errorf("OrIfFalsy(zero) = %v, want %v", got, zero)
	}
}

func TestOrIfFalsyEveryComparableType(t *testing.T) {
	checkFalsy[int](t, 0, 1, -1)
	checkFalsy[int8](t, 0, 1, math.MinInt8)
	checkFalsy[int16](t, 0, 1, math.MinInt16)
	checkFalsy[int32](t, 0, 1, math.MinInt32)
	checkFalsy[int64](t, 0, 1, math.MinInt64)
	checkFalsy[uint](t, 0, 1, math.MaxUint)
	checkFalsy[uint8](t, 0, 1, math.MaxUint8)
	checkFalsy[uint16](t, 0, 1, math.MaxUint16)
	checkFalsy[uint32](t, 0, 1, math.MaxUint32)
	checkFalsy[uint64](t, 0, 1, math.MaxUint64)
	checkFalsy[uintptr](t, 0, 1, ^uintptr(0))
	checkFalsy[float32](t, 0, 1.5, -1.5)
	checkFalsy[float64](t, 0, 1.5, math.Inf(-1))
	checkFalsy[string](t, "", "a", "é")
	checkFalsy[bool](t, false, true, true)
	checkFalsy[meters](t, 0, 1, 2)
	checkFalsy[word](t, "", "a", "b")
	checkFalsy[ratio](t, 0, 1, 2)
	checkFalsy[flag](t, false, true, true)
	checkFalsy[box](t, box{}, box{1}, box{2})
	checkFalsy[ints](t, ints{}, ints{1, 0}, ints{0, 2})
	one, two := new(int), new(int)
	checkFalsy[*int](t, nil, one, two)
	checkFalsy[any](t, nil, 1, "x")
	var none chan int
	first, second := make(chan int), make(chan int)
	checkFalsy[chan int](t, none, first, second)
}

// Go judges by comparison with the type's own zero: a non-nil interface
// holding a zero is a value, and so is an empty-but-non-nil pointer target.
func TestOrIfFalsyZeroOfTheTypeOnly(t *testing.T) {
	var absent any
	if got := OrIfFalsy[any](absent, 0); got != any(0) {
		t.Errorf("OrIfFalsy(nil, 0) = %v, want the 0 inside the interface", got)
	}
	if got := OrIfFalsy[any](0, 7); got != any(0) {
		t.Errorf("OrIfFalsy(any(0), 7) = %v, want any(0), which is not the interface's zero", got)
	}
	if got := OrIfFalsy[any]("", 7); got != any("") {
		t.Errorf(`OrIfFalsy(any(""), 7) = %v`, got)
	}
	// An uncomparable value inside an interface is never compared with
	// another of its own type, so no run-time panic.
	if got := OrIfFalsy[any]([]int{1}, 7); got == nil {
		t.Error("a slice in an interface came back nil")
	}
	zero := 0
	if got := OrIfFalsy(&zero, nil); got != &zero {
		t.Errorf("a pointer to a zero was passed over: %v", got)
	}
}

// A slice cannot be passed at all: `[]int does not satisfy comparable`.
// Nothing runs for that row; it is the compiler's.

func checkNil[T any](t *testing.T, a, b *T) {
	t.Helper()
	if got := OrIfNil[T](nil, a, b); got != a {
		t.Errorf("OrIfNil(nil, a, b) = %p, want %p", got, a)
	}
	if got := OrIfNil[T](b, a); got != b {
		t.Errorf("OrIfNil(b, a) = %p, want %p", got, b)
	}
	if got := OrIfNil[T](nil, nil); got != nil {
		t.Errorf("OrIfNil(nil, nil) = %p, want nil", got)
	}
	if got := OrIfNil[T](); got != nil {
		t.Errorf("OrIfNil() = %p, want nil", got)
	}
	if got := OrIfNil[T](nil...); got != nil {
		t.Errorf("OrIfNil(nil...) = %p, want nil", got)
	}
}

func TestOrIfNilEveryType(t *testing.T) {
	zero, five := 0, 5
	checkNil(t, &zero, &five)
	var i8a, i8b int8
	checkNil(t, &i8a, &i8b)
	var ua, ub uint64
	checkNil(t, &ua, &ub)
	var fa, fb float32
	checkNil(t, &fa, &fb)
	var sa, sb string
	checkNil(t, &sa, &sb)
	var ba, bb bool
	checkNil(t, &ba, &bb)
	var boxA, boxB box
	checkNil(t, &boxA, &boxB)
	var mA, mB meters
	checkNil(t, &mA, &mB)
	sliceA, sliceB := []int{1}, []int(nil)
	checkNil(t, &sliceA, &sliceB)
	mapA, mapB := map[string]int{}, map[string]int(nil)
	checkNil(t, &mapA, &mapB)
	var funcA, funcB func()
	checkNil(t, &funcA, &funcB)
	var ifaceA, ifaceB opaque
	checkNil(t, &ifaceA, &ifaceB)
}

// Only nil triggers the fallback: a pointer to a zero, an empty string or
// false is a present value and the same pointer comes back.
func TestOrIfNilAZeroValueIsPresent(t *testing.T) {
	zero := 0
	if got := OrIfNil(nil, &zero); got != &zero || *got != 0 {
		t.Errorf("OrIfNil(nil, &0) = %v", got)
	}
	empty := ""
	if got := OrIfNil(&empty, nil); got != &empty {
		t.Errorf("OrIfNil(&\"\", nil) = %v", got)
	}
	no := false
	if got := OrIfNil(&no); got != &no {
		t.Errorf("OrIfNil(&false) = %v", got)
	}
	nilMap := map[string]int(nil)
	if got := OrIfNil(&nilMap); got == nil {
		t.Error("a pointer to a nil map is a present pointer")
	}
}

func TestNullishArgumentCounts(t *testing.T) {
	// Variadic, so long lists work and the first hit wins.
	vs := make([]int, 1000)
	vs[999] = 7
	if got := OrIfFalsy(vs...); got != 7 {
		t.Errorf("OrIfFalsy(long) = %d", got)
	}
	ps := make([]*int, 1000)
	ps[999] = &vs[999]
	if got := OrIfNil(ps...); got != &vs[999] {
		t.Errorf("OrIfNil(long) = %v", got)
	}
}

func TestNullishAllocateNothing(t *testing.T) {
	x := 3
	args := []int{0, 3}
	ptrs := []*int{nil, &x}
	if got := testing.AllocsPerRun(20, func() { sinkInt = OrIfFalsy(args...) }); got != 0 {
		t.Errorf("OrIfFalsy made %v allocations", got)
	}
	if got := testing.AllocsPerRun(20, func() { sinkPtr = OrIfNil(ptrs...) }); got != 0 {
		t.Errorf("OrIfNil made %v allocations", got)
	}
}

var (
	sinkInt int
	sinkPtr *int
)
