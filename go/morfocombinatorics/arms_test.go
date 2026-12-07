package morfocombinatorics

import (
	"cmp"
	"fmt"
	"math"
	"slices"
	"strings"
	"testing"
)

// Every instantiation of the four functions, and what the doc promises
// beyond the shape of the answer: laziness on sizes that would explode, a
// fresh slice per item, the positions (not the values) being enumerated.

type (
	list    []int
	meters  int32
	bytes_  uint8
	word    string
	celsius float64
)

func checkNextPrev[T cmp.Ordered](t *testing.T, a, b, c T) {
	t.Helper()
	arrangements := [][]T{{a, b, c}, {a, c, b}, {b, a, c}, {b, c, a}, {c, a, b}, {c, b, a}}
	vs := []T{a, b, c}
	for _, want := range arrangements[1:] {
		if !NextPermutation(vs) {
			t.Fatalf("NextPermutation returned false before %v", want)
		}
		if !slices.Equal(vs, want) {
			t.Fatalf("NextPermutation = %v, want %v", vs, want)
		}
	}
	if NextPermutation(vs) || !slices.Equal(vs, []T{a, b, c}) {
		t.Errorf("after the last arrangement: %v, want the wrap to ascending and false", vs)
	}
	vs = []T{c, b, a}
	for i := len(arrangements) - 2; i >= 0; i-- {
		if !PrevPermutation(vs) || !slices.Equal(vs, arrangements[i]) {
			t.Fatalf("PrevPermutation = %v, want %v", vs, arrangements[i])
		}
	}
	if PrevPermutation(vs) || !slices.Equal(vs, []T{c, b, a}) {
		t.Errorf("after the first arrangement: %v, want the wrap to descending and false", vs)
	}
	for _, short := range [][]T{nil, {}, {a}} {
		before := slices.Clone(short)
		if NextPermutation(short) || PrevPermutation(short) || !slices.Equal(short, before) {
			t.Errorf("a %d-element input moved or reported a next arrangement", len(short))
		}
	}
}

func TestEveryOrderedType(t *testing.T) {
	checkNextPrev[int](t, -1, 0, 1)
	checkNextPrev[int8](t, math.MinInt8, 0, math.MaxInt8)
	checkNextPrev[int16](t, math.MinInt16, 0, math.MaxInt16)
	checkNextPrev[int32](t, math.MinInt32, 0, math.MaxInt32)
	checkNextPrev[int64](t, math.MinInt64, 0, math.MaxInt64)
	checkNextPrev[uint](t, 0, 1, math.MaxUint)
	checkNextPrev[uint8](t, 0, 1, math.MaxUint8)
	checkNextPrev[uint16](t, 0, 1, math.MaxUint16)
	checkNextPrev[uint32](t, 0, 1, math.MaxUint32)
	checkNextPrev[uint64](t, 0, 1, math.MaxUint64)
	checkNextPrev[uintptr](t, 0, 1, ^uintptr(0))
	checkNextPrev[float32](t, -math.MaxFloat32, 0, math.MaxFloat32)
	checkNextPrev[float64](t, math.Inf(-1), 0, math.Inf(1))
	checkNextPrev[string](t, "a", "b", "é")
	checkNextPrev[meters](t, -1, 0, 1)
	checkNextPrev[bytes_](t, 0, 1, 2)
	checkNextPrev[word](t, "a", "b", "c")
	checkNextPrev[celsius](t, -1.5, 0, 1.5)
}

// Elements of any type, including those with no ordering or comparison.
func checkSelections[T any](t *testing.T, vs [3]T, equal func(a, b T) bool) {
	t.Helper()
	input := vs[:]
	same := func(got, want []T) bool {
		return slices.EqualFunc(got, want, equal)
	}
	var combos [][]T
	for s := range Combinations(input, 2) {
		combos = append(combos, s)
	}
	wantCombos := [][]T{{vs[0], vs[1]}, {vs[0], vs[2]}, {vs[1], vs[2]}}
	if len(combos) != 3 || !same(combos[0], wantCombos[0]) || !same(combos[1], wantCombos[1]) || !same(combos[2], wantCombos[2]) {
		t.Errorf("Combinations = %v", combos)
	}
	var perms [][]T
	for s := range Permutations(input, 2) {
		perms = append(perms, s)
	}
	wantPerms := [][]T{
		{vs[0], vs[1]}, {vs[0], vs[2]}, {vs[1], vs[0]}, {vs[1], vs[2]}, {vs[2], vs[0]}, {vs[2], vs[1]},
	}
	if len(perms) != 6 {
		t.Fatalf("Permutations gave %d", len(perms))
	}
	for i, want := range wantPerms {
		if !same(perms[i], want) {
			t.Errorf("Permutations[%d] = %v, want %v", i, perms[i], want)
		}
	}
}

func TestSelectionsEveryType(t *testing.T) {
	eq := func(a, b int) bool { return a == b }
	checkSelections(t, [3]int{1, 2, 3}, eq)
	checkSelections(t, [3]int8{1, 2, 3}, func(a, b int8) bool { return a == b })
	checkSelections(t, [3]uint64{1, 2, math.MaxUint64}, func(a, b uint64) bool { return a == b })
	checkSelections(t, [3]string{"a", "b", "c"}, func(a, b string) bool { return a == b })
	checkSelections(t, [3]float64{1.5, math.NaN(), 3}, func(a, b float64) bool { return a == b || (a != a && b != b) })
	checkSelections(t, [3][]int{{1}, {2}, {3}}, slices.Equal[[]int])
	checkSelections(t, [3]list{{1}, {2}, {3}}, func(a, b list) bool { return slices.Equal(a, b) })
	checkSelections(t, [3]func() int{func() int { return 1 }, func() int { return 2 }, func() int { return 3 }},
		func(a, b func() int) bool { return a() == b() })
}

// C(n, r) and n!/(n-r)!, and the order by position: a repeated value still
// occupies distinct positions.
func TestDuplicatesAreNotEliminated(t *testing.T) {
	var got []string
	for s := range Combinations([]int{1, 1, 2}, 2) {
		got = append(got, fmt.Sprint(s))
	}
	if want := []string{"[1 1]", "[1 2]", "[1 2]"}; !slices.Equal(got, want) {
		t.Errorf("Combinations = %v, want %v", got, want)
	}
	got = nil
	for s := range Permutations([]int{1, 1}, 2) {
		got = append(got, fmt.Sprint(s))
	}
	if want := []string{"[1 1]", "[1 1]"}; !slices.Equal(got, want) {
		t.Errorf("Permutations = %v, want %v", got, want)
	}
}

func TestSelectionsBoundaries(t *testing.T) {
	collect := func(seq func(func([]int) bool)) [][]int {
		var out [][]int
		for s := range seq {
			out = append(out, s)
		}
		return out
	}
	input := []int{1, 2, 3}
	for name, seq := range map[string]func(int) func(func([]int) bool){
		"Combinations": func(r int) func(func([]int) bool) { return Combinations(input, r) },
		"Permutations": func(r int) func(func([]int) bool) { return Permutations(input, r) },
	} {
		if got := collect(seq(0)); len(got) != 1 || len(got[0]) != 0 {
			t.Errorf("%s(r=0) = %v, want one empty selection", name, got)
		}
		for _, r := range []int{4, 5, 1 << 40, math.MaxInt - 1, math.MaxInt} {
			if got := collect(seq(r)); len(got) != 0 {
				t.Errorf("%s(r=%d) = %v, want nothing", name, r, got)
			}
		}
	}
	if got := collect(Combinations[int](nil, 0)); len(got) != 1 || len(got[0]) != 0 {
		t.Errorf("Combinations(nil, 0) = %v", got)
	}
	if got := collect(Permutations[int](nil, 0)); len(got) != 1 || len(got[0]) != 0 {
		t.Errorf("Permutations(nil, 0) = %v", got)
	}
	if got := collect(Combinations[int](nil, 1)); len(got) != 0 {
		t.Errorf("Combinations(nil, 1) = %v", got)
	}
	if got := collect(Permutations[int](nil, 1)); len(got) != 0 {
		t.Errorf("Permutations(nil, 1) = %v", got)
	}
}

// A negative r fails at the call, before anything is ranged.
func TestNegativeSizePanicsAtTheCall(t *testing.T) {
	calls := map[string]func(int){
		"Combinations": func(r int) { Combinations([]int{1, 2}, r) },
		"Permutations": func(r int) { Permutations([]int{1, 2}, r) },
	}
	for name, call := range calls {
		for _, r := range []int{-1, math.MinInt} {
			t.Run(fmt.Sprintf("%s r=%d", name, r), func(t *testing.T) {
				defer func() {
					text := fmt.Sprint(recover())
					if !containsAll(text, name, fmt.Sprint(r)) {
						t.Errorf("the panic is %q", text)
					}
				}()
				call(r)
				t.Error("no panic at the call")
			})
		}
	}
}

func containsAll(s string, parts ...string) bool {
	for _, p := range parts {
		if !strings.Contains(s, p) {
			return false
		}
	}
	return true
}

// Sizes that would explode if a single step materialized them: a loop
// that breaks must cost only what it drew.
func TestHugeSizesStayLazy(t *testing.T) {
	const n = 100_000
	vs := make([]int, n)
	for i := range vs {
		vs[i] = i
	}
	seen := 0
	for s := range Combinations(vs, n/2) {
		if len(s) != n/2 || s[0] != 0 || s[len(s)-2] != n/2-2 {
			t.Fatalf("selection %d looks wrong", seen)
		}
		seen++
		if seen == 3 {
			break
		}
	}
	if seen != 3 {
		t.Errorf("Combinations gave %d items", seen)
	}

	seen = 0
	for s := range Permutations(vs, n/2) {
		if len(s) != n/2 {
			t.Fatalf("selection %d looks wrong", seen)
		}
		seen++
		if seen == 3 {
			break
		}
	}
	if seen != 3 {
		t.Errorf("Permutations gave %d items", seen)
	}

	// C(64, 32) is about 1.8e18: this ends only because nothing runs ahead.
	stop := 0
	for range Combinations(vs[:64], 32) {
		stop++
		if stop == 1000 {
			break
		}
	}
	if stop != 1000 {
		t.Errorf("stopped after %d", stop)
	}
	// Building the sequence draws nothing at all.
	_ = Permutations(vs, n)
	_ = Combinations(vs, n)
}

// Each item is its own array: holding on to all of them, and writing
// through one, disturbs neither the others nor the input.
func TestSelectionsAreFreshAndIndependent(t *testing.T) {
	input := []int{1, 2, 3, 4}
	for name, seq := range map[string]func(func([]int) bool){
		"Combinations": Combinations(input, 2),
		"Permutations": Permutations(input, 2),
	} {
		t.Run(name, func(t *testing.T) {
			var kept [][]int
			var copies [][]int
			for s := range seq {
				if len(kept) > 0 && &s[0] == &kept[len(kept)-1][0] {
					t.Fatal("the same array was yielded twice")
				}
				kept = append(kept, s)
				copies = append(copies, slices.Clone(s))
			}
			for i, s := range kept {
				if !slices.Equal(s, copies[i]) {
					t.Errorf("item %d changed after it was yielded: %v, was %v", i, s, copies[i])
				}
				s[0] = -1
			}
			if !slices.Equal(input, []int{1, 2, 3, 4}) {
				t.Errorf("writing an item reached the input: %v", input)
			}
		})
	}
}

// Restartable: walking the same sequence twice gives the same items.
func TestSequencesCanBeWalkedTwice(t *testing.T) {
	input := []int{1, 2, 3}
	render := func(seq func(func([]int) bool)) string {
		var out []string
		for s := range seq {
			out = append(out, fmt.Sprint(s))
		}
		return fmt.Sprint(out)
	}
	for name, seq := range map[string]func(func([]int) bool){
		"Combinations": Combinations(input, 2),
		"Permutations": Permutations(input, 2),
	} {
		if first, second := render(seq), render(seq); first != second {
			t.Errorf("%s changed between walks: %s, %s", name, first, second)
		}
	}
}

// NaN compares false with everything: the walk must not run off the
// slice, whatever order it settles on; the doc leaves the order open.
func TestNextPrevWithNaNStayInsideTheSlice(t *testing.T) {
	nan := math.NaN()
	inputs := [][]float64{{nan}, {nan, nan}, {1, nan}, {nan, 1}, {1, nan, 2}, {nan, 1, nan}, {3, 2, nan, 1}}
	for _, input := range inputs {
		next := slices.Clone(input)
		prev := slices.Clone(input)
		for range 32 {
			NextPermutation(next)
			PrevPermutation(prev)
		}
		if len(next) != len(input) || len(prev) != len(input) {
			t.Errorf("the length changed for %v", input)
		}
	}
}
