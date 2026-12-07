package morfosets

import (
	"maps"
	"math"
	"testing"
)

// The relations over each element kind and the promises their cost rows
// make: docs/modules/sets.md.

type (
	meters int32
	word   string
	box    struct{ a, b int }
)

func of[T comparable](vs ...T) map[T]struct{} {
	s := make(map[T]struct{}, len(vs))
	for _, v := range vs {
		s[v] = struct{}{}
	}
	return s
}

func checkRelations[T comparable](t *testing.T, a, b, c T) {
	t.Helper()
	ab, bc, abc, empty := of(a, b), of(b, c), of(a, b, c), of[T]()
	onlyA := of(a)

	if !IsSubset(ab, abc) || IsSubset(abc, ab) {
		t.Errorf("IsSubset direction is wrong")
	}
	if !IsSuperset(abc, ab) || IsSuperset(ab, abc) {
		t.Errorf("IsSuperset direction is wrong")
	}
	if !IsSubset(empty, abc) || !IsDisjoint(empty, abc) || IsSuperset(empty, abc) || !IsSuperset(empty, empty) || !IsSuperset(abc, empty) {
		t.Errorf("an empty set's relations are wrong")
	}
	if !IsSubset(ab, ab) || !IsSuperset(ab, ab) || IsDisjoint(ab, ab) || !IsDisjoint(empty, empty) {
		t.Errorf("equal sets' relations are wrong")
	}
	if IsDisjoint(ab, bc) || !IsDisjoint(onlyA, bc) {
		t.Errorf("IsDisjoint is wrong")
	}

	sym := SymmetricDifference(ab, bc)
	if want := of(a, c); !maps.Equal(sym, want) {
		t.Errorf("SymmetricDifference = %v, want %v", sym, want)
	}
	if got := SymmetricDifference(ab, empty); !maps.Equal(got, ab) {
		t.Errorf("SymmetricDifference(ab, empty) = %v", got)
	}
	if got := SymmetricDifference(empty, ab); !maps.Equal(got, ab) {
		t.Errorf("SymmetricDifference(empty, ab) = %v", got)
	}
	if got := SymmetricDifference(ab, ab); len(got) != 0 {
		t.Errorf("SymmetricDifference(ab, ab) = %v", got)
	}
}

func TestEveryComparableType(t *testing.T) {
	checkRelations[int](t, 1, 2, 3)
	checkRelations[int8](t, math.MinInt8, 0, math.MaxInt8)
	checkRelations[int16](t, math.MinInt16, 0, math.MaxInt16)
	checkRelations[int32](t, math.MinInt32, 0, math.MaxInt32)
	checkRelations[int64](t, math.MinInt64, 0, math.MaxInt64)
	checkRelations[uint](t, 0, 1, math.MaxUint)
	checkRelations[uint8](t, 0, 1, math.MaxUint8)
	checkRelations[uint16](t, 0, 1, math.MaxUint16)
	checkRelations[uint32](t, 0, 1, math.MaxUint32)
	checkRelations[uint64](t, 0, 1, math.MaxUint64)
	checkRelations[uintptr](t, 0, 1, ^uintptr(0))
	checkRelations[float32](t, -1.5, 0, 1.5)
	checkRelations[float64](t, -1.5, 0, 1.5)
	checkRelations[string](t, "", "a", "é")
	checkRelations[meters](t, 1, 2, 3)
	checkRelations[word](t, "a", "b", "c")
	checkRelations[box](t, box{1, 2}, box{2, 1}, box{2, 2})
	checkRelations[[2]int](t, [2]int{1, 2}, [2]int{2, 1}, [2]int{2, 2})
	x, y, z := new(int), new(int), new(int)
	checkRelations[*int](t, x, y, z)
	checkRelations[any](t, 1, "1", 1.5)
}

// nil maps are sets with nothing in them: reads never panic.
func TestNilSetsAreEmptySets(t *testing.T) {
	var none map[int]struct{}
	one := of(1)
	if !IsSubset(none, one) || !IsSuperset(one, none) || !IsDisjoint(none, one) || !IsDisjoint(one, none) {
		t.Errorf("a nil set was not the empty set")
	}
	if IsSubset(one, none) {
		t.Errorf("IsSubset(one, nil) = true")
	}
	if !IsSubset(none, none) || !IsSuperset(none, none) || !IsDisjoint(none, none) {
		t.Errorf("two nil sets")
	}
	if got := SymmetricDifference(none, none); got == nil || len(got) != 0 {
		t.Errorf("SymmetricDifference(nil, nil) = %v, want an empty non-nil set", got)
	}
	if got := SymmetricDifference(one, none); !maps.Equal(got, one) {
		t.Errorf("SymmetricDifference(one, nil) = %v", got)
	}
}

// A NaN key is in the map and can never be found: membership is the host's
// own ==. Nothing checks anything about the answers beyond not treating it
// as a member; the two sets below hold it, and lookups do not.
func TestNaNElementsAreNeverFound(t *testing.T) {
	nan := math.NaN()
	s, other := map[float64]struct{}{nan: {}, 1: {}}, map[float64]struct{}{nan: {}, 1: {}, 2: {}}
	if IsSubset(s, other) {
		t.Error("a NaN was found in another set")
	}
	if !IsDisjoint(map[float64]struct{}{nan: {}}, other) {
		t.Error("two NaNs were treated as a shared element")
	}
}

func TestSymmetricDifferenceLeavesItsInputs(t *testing.T) {
	s, other := of(1, 2), of(2, 3)
	before1, before2 := maps.Clone(s), maps.Clone(other)
	result := SymmetricDifference(s, other)
	result[42] = struct{}{}
	if !maps.Equal(s, before1) || !maps.Equal(other, before2) {
		t.Errorf("the inputs changed: %v, %v", s, other)
	}
	copied := SymmetricDifference(s, of[int]())
	copied[42] = struct{}{}
	if _, ok := s[42]; ok {
		t.Error("the copy of a set handed back the set itself")
	}
}

// The size shortcut, which the map's distinct elements make sound: a set
// larger than the one it is tested against is not its subset, however its
// elements compare, NaNs and all.
func TestSizeShortcutRefusesALargerSet(t *testing.T) {
	large := of(1, 2, 3, 4)
	small := of(1, 2)
	if IsSubset(large, small) || IsSuperset(small, large) {
		t.Error("a larger set was called a subset")
	}
}

func TestCostPredicatesAllocateNothing(t *testing.T) {
	s, other := make(map[int]struct{}), make(map[int]struct{})
	for i := range 64 {
		s[i], other[i] = struct{}{}, struct{}{}
	}
	if got := testing.AllocsPerRun(20, func() { sinkBool = IsSubset(s, other) }); got != 0 {
		t.Errorf("IsSubset made %v allocations", got)
	}
	if got := testing.AllocsPerRun(20, func() { sinkBool = IsSuperset(s, other) }); got != 0 {
		t.Errorf("IsSuperset made %v allocations", got)
	}
	if got := testing.AllocsPerRun(20, func() { sinkBool = IsDisjoint(s, other) }); got != 0 {
		t.Errorf("IsDisjoint made %v allocations", got)
	}
}

// One allocation of the result, spent as a make with its final size: no
// more than the hand-written reference makes, so nothing regrows.
func TestCostSymmetricDifferenceIsOneMap(t *testing.T) {
	for _, n := range []int{10, 1000} {
		s, other := make(map[int]struct{}, n), make(map[int]struct{}, n)
		for i := range n {
			s[i], other[i+n/2] = struct{}{}, struct{}{}
		}
		reference := testing.AllocsPerRun(20, func() {
			out := make(map[int]struct{}, n*2)
			for v := range s {
				if _, ok := other[v]; !ok {
					out[v] = struct{}{}
				}
			}
			for v := range other {
				if _, ok := s[v]; !ok {
					out[v] = struct{}{}
				}
			}
			sinkMap = out
		})
		got := testing.AllocsPerRun(20, func() { sinkMap = SymmetricDifference(s, other) })
		if got > reference {
			t.Errorf("n=%d: %v allocations, the reference makes %v", n, got, reference)
		}
	}
}

var (
	sinkBool bool
	sinkMap  map[int]struct{}
)
