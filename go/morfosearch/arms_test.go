package morfosearch

import (
	"math"
	"math/rand/v2"
	"slices"
	"testing"
)

// Search and Mismatch over each comparable kind, against a plain reference.

type (
	meters int32
	word   string
	box    struct{ a, b int }
)

func checkSearch[T comparable](t *testing.T, a, b, c T) {
	t.Helper()
	vs := []T{a, b, a, b, c}
	cases := []struct {
		sub  []T
		want int
	}{
		{nil, 0},
		{[]T{}, 0},
		{[]T{a}, 0},
		{[]T{b}, 1},
		{[]T{b, a}, 1},
		{[]T{b, c}, 3},
		{[]T{a, b, c}, 2},
		{[]T{c, a}, -1},
		{[]T{a, b, a, b, c}, 0},
		{[]T{a, b, a, b, c, c}, -1},
	}
	for _, tc := range cases {
		if got := Search(vs, tc.sub); got != tc.want {
			t.Errorf("Search(%v, %v) = %d, want %d", vs, tc.sub, got, tc.want)
		}
	}
	if got := Search(nil, []T{a}); got != -1 {
		t.Errorf("Search(nil, [a]) = %d", got)
	}
	if got := Search[T](nil, nil); got != 0 {
		t.Errorf("Search(nil, nil) = %d", got)
	}

	if got := Mismatch([]T{a, b, c}, []T{a, b, c}); got != 3 {
		t.Errorf("Mismatch(equal) = %d", got)
	}
	if got := Mismatch([]T{a, b}, []T{a, c, c}); got != 1 {
		t.Errorf("Mismatch(differ at 1) = %d", got)
	}
	if got := Mismatch([]T{c, a}, []T{a}); got != 0 {
		t.Errorf("Mismatch(differ at 0) = %d", got)
	}
	if got := Mismatch([]T{a, b}, []T{a, b, c}); got != 2 {
		t.Errorf("Mismatch(prefix) = %d", got)
	}
	if got := Mismatch([]T{a, b, c}, []T{a, b}); got != 2 {
		t.Errorf("Mismatch(prefix, the other way) = %d", got)
	}
	if got := Mismatch[T](nil, []T{a}); got != 0 {
		t.Errorf("Mismatch(nil, [a]) = %d", got)
	}
	if got := Mismatch[T](nil, nil); got != 0 {
		t.Errorf("Mismatch(nil, nil) = %d", got)
	}
}

func TestEveryComparableType(t *testing.T) {
	checkSearch[int](t, 1, 2, 3)
	checkSearch[int8](t, math.MinInt8, 0, math.MaxInt8)
	checkSearch[int16](t, math.MinInt16, 0, math.MaxInt16)
	checkSearch[int32](t, math.MinInt32, 0, math.MaxInt32)
	checkSearch[int64](t, math.MinInt64, 0, math.MaxInt64)
	checkSearch[uint](t, 0, 1, math.MaxUint)
	checkSearch[uint8](t, 0, 1, math.MaxUint8)
	checkSearch[uint16](t, 0, 1, math.MaxUint16)
	checkSearch[uint32](t, 0, 1, math.MaxUint32)
	checkSearch[uint64](t, 0, 1, math.MaxUint64)
	checkSearch[uintptr](t, 0, 1, ^uintptr(0))
	checkSearch[float32](t, -1.5, 0, 1.5)
	checkSearch[float64](t, -1.5, 0, 1.5)
	checkSearch[string](t, "", "a", "é")
	checkSearch[meters](t, 1, 2, 3)
	checkSearch[word](t, "a", "b", "c")
	checkSearch[box](t, box{1, 2}, box{2, 1}, box{2, 2})
	checkSearch[[2]int](t, [2]int{1, 2}, [2]int{2, 1}, [2]int{2, 2})
	x, y, z := new(int), new(int), new(int)
	checkSearch[*int](t, x, y, z)
	checkSearch[any](t, 1, "1", 1.5)
}

// Booleans have only two values, too few for the three-element body above.
func TestSearchAndMismatchBool(t *testing.T) {
	if got := Search([]bool{true, false, true}, []bool{false, true}); got != 1 {
		t.Errorf("Search = %d", got)
	}
	if got := Mismatch([]bool{true, false}, []bool{true, true}); got != 1 {
		t.Errorf("Mismatch = %d", got)
	}
}

// The host's own ==: a NaN is found nowhere, the two zeroes are one.
func TestSearchAndMismatchFloats(t *testing.T) {
	nan := math.NaN()
	negZero := math.Copysign(0, -1)
	if got := Search([]float64{nan, 1}, []float64{nan}); got != -1 {
		t.Errorf("Search(NaN) = %d, want -1", got)
	}
	if got := Search([]float64{1, 0}, []float64{negZero}); got != 1 {
		t.Errorf("Search(-0) = %d, want 1", got)
	}
	if got := Mismatch([]float64{nan}, []float64{nan}); got != 0 {
		t.Errorf("Mismatch(NaN, NaN) = %d, want 0", got)
	}
	if got := Mismatch([]float64{0, 1}, []float64{negZero, 1}); got != 2 {
		t.Errorf("Mismatch(0, -0) = %d, want 2", got)
	}
}

// A value in an interface that cannot be compared panics when it meets
// another of its own type: past the first difference there must be no
// comparison at all, which is what makes this an early-exit test.
func TestMismatchStopsAtTheFirstDifference(t *testing.T) {
	bomb := []int{1}
	a := []any{1, 2, 3, bomb}
	b := []any{1, 9, 3, bomb}
	if got := Mismatch(a, b); got != 1 {
		t.Errorf("Mismatch = %d, want 1", got)
	}
	// And it does compare every position up to the difference.
	defer func() {
		if recover() == nil {
			t.Error("Mismatch skipped a position before the difference")
		}
	}()
	Mismatch([]any{bomb, 1}, []any{bomb, 2})
}

func TestSearchStopsAtTheFirstMatch(t *testing.T) {
	bomb := []int{1}
	vs := []any{1, 2, 3, bomb, bomb}
	if got := Search(vs, []any{2, 3}); got != 1 {
		t.Errorf("Search = %d, want 1", got)
	}
	// The scan past a failed start stops comparing that start at once.
	if got := Search([]any{1, 7, 2, 3}, []any{2, 3}); got != 2 {
		t.Errorf("Search = %d, want 2", got)
	}
	// A partial match checks the sub's elements in order and no further:
	// the bomb at the end of sub is reached only where the prefix held.
	if got := Search([]any{1, 2, 9}, []any{1, 2, 5, bomb}); got != -1 {
		t.Errorf("Search = %d, want -1", got)
	}
}

// Seeded random inputs against a separately written reference.
func TestSearchAgainstAReference(t *testing.T) {
	reference := func(vs, sub []int) int {
		for i := 0; i+len(sub) <= len(vs); i++ {
			if slices.Equal(vs[i:i+len(sub)], sub) {
				return i
			}
		}
		return -1
	}
	const seed = 2026
	r := rand.New(rand.NewPCG(seed, seed))
	for trial := range 3000 {
		n, m := r.IntN(12), r.IntN(5)
		vs, sub := make([]int, n), make([]int, m)
		for i := range vs {
			vs[i] = r.IntN(3)
		}
		for i := range sub {
			sub[i] = r.IntN(3)
		}
		if got, want := Search(vs, sub), reference(vs, sub); got != want {
			t.Fatalf("seed %d trial %d: Search(%v, %v) = %d, want %d", seed, trial, vs, sub, got, want)
		}
	}
}

func TestSearchMismatchLeaveTheirInputs(t *testing.T) {
	a, b := []int{1, 2, 3}, []int{2, 3}
	Search(a, b)
	Mismatch(a, b)
	if !slices.Equal(a, []int{1, 2, 3}) || !slices.Equal(b, []int{2, 3}) {
		t.Errorf("the inputs changed: %v, %v", a, b)
	}
}

func TestCostSearchMismatchAllocateNothing(t *testing.T) {
	vs := make([]int, 1000)
	sub := append(make([]int, 10), 1)
	if got := testing.AllocsPerRun(20, func() { sink = Search(vs, sub) }); got != 0 {
		t.Errorf("Search made %v allocations", got)
	}
	if got := testing.AllocsPerRun(20, func() { sink = Mismatch(vs, vs) }); got != 0 {
		t.Errorf("Mismatch made %v allocations", got)
	}
}

var sink int
