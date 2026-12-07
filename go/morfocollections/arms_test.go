package morfocollections

import (
	"cmp"
	"fmt"
	"maps"
	"math"
	"reflect"
	"slices"
	"strings"
	"testing"
)

// Every element type and every shape of slice the constraints admit. The
// expected answers are spelled from five values a < b < c < d < e, so one
// body serves all of them and the arithmetic of no type is involved.

type (
	list[E any] []E
	Ints        []int
	Names       map[string]int
	celsius     float64
	id          int32
	word        string
	idList      []id
)

func panicText(f func()) (text string, panicked bool) {
	defer func() {
		if r := recover(); r != nil {
			text, panicked = fmt.Sprint(r), true
		}
	}()
	f()
	return "", false
}

func checkPanics(t *testing.T, what string, f func()) string {
	t.Helper()
	text, panicked := panicText(f)
	if !panicked {
		t.Errorf("%s did not panic", what)
	}
	return text
}

func equalSlice[E comparable](t *testing.T, what string, got, want []E) {
	t.Helper()
	if !slices.Equal(got, want) {
		t.Errorf("%s = %v, want %v", what, got, want)
	}
}

func collectRuns[S ~[]E, E any](seq func(func(S) bool)) []S {
	var out []S
	for run := range seq {
		out = append(out, slices.Clone(run))
	}
	return out
}

func checkArms[S ~[]E, E cmp.Ordered](t *testing.T, vs [5]E) {
	t.Helper()
	a, b, c, d, e := vs[0], vs[1], vs[2], vs[3], vs[4]
	input := S{c, a, e, a, b}
	original := slices.Clone(input)

	if got := Count(input, a); got != 2 {
		t.Errorf("Count(a) = %d, want 2", got)
	}
	if got := Count(input, d); got != 0 {
		t.Errorf("Count(d) = %d, want 0", got)
	}
	if got := CountFunc(input, func(v E) bool { return v == a || v == c }); got != 3 {
		t.Errorf("CountFunc = %d, want 3", got)
	}
	if got, want := Counter(input), (map[E]int{c: 1, a: 2, e: 1, b: 1}); !maps.Equal(got, want) {
		t.Errorf("Counter = %v, want %v", got, want)
	}
	if got := At(input, 0); got != c {
		t.Errorf("At(0) = %v, want %v", got, c)
	}
	if got := At(input, -1); got != b {
		t.Errorf("At(-1) = %v, want %v", got, b)
	}
	if got := At(input, -5); got != c {
		t.Errorf("At(-5) = %v, want %v", got, c)
	}
	var kept S = Distinct(input)
	equalSlice(t, "Distinct", []E(kept), []E{c, a, e, b})

	var merged S = Merge(S{a, c, e}, S{b, c, d})
	equalSlice(t, "Merge", []E(merged), []E{a, b, c, c, d, e})

	scratch := slices.Clone(input)
	if got := NthElement(scratch, 2); got != b {
		t.Errorf("NthElement(2) = %v, want %v", got, b)
	}
	var smallest S = Smallest(input, 3)
	equalSlice(t, "Smallest(3)", []E(smallest), []E{a, a, b})
	var largest S = Largest(input, 2)
	equalSlice(t, "Largest(2)", []E(largest), []E{e, c})

	var taken S = TakeWhile(input, func(v E) bool { return v != e })
	equalSlice(t, "TakeWhile", []E(taken), []E{c, a})
	var dropped S = DropWhile(input, func(v E) bool { return v != e })
	equalSlice(t, "DropWhile", []E(dropped), []E{e, a, b})

	yes, no := Partition(input, func(v E) bool { return v == a })
	equalSlice(t, "Partition kept", yes, []E{a, a})
	equalSlice(t, "Partition rest", no, []E{c, e, b})

	groups := GroupBy(input, func(v E) E { return v })
	if len(groups) != 4 || !slices.Equal(groups[a], []E{a, a}) || !slices.Equal(groups[b], []E{b}) ||
		!slices.Equal(groups[c], []E{c}) || !slices.Equal(groups[e], []E{e}) {
		t.Errorf("GroupBy = %v", groups)
	}

	windows := collectRuns[S](Windows(input, 4))
	if len(windows) != 2 || !slices.Equal([]E(windows[0]), []E{c, a, e, a}) || !slices.Equal([]E(windows[1]), []E{a, e, a, b}) {
		t.Errorf("Windows(4) = %v", windows)
	}

	runs := collectRuns[S](ChunkBy(S{a, a, b, c, c}, func(x, y E) bool { return x == y }))
	if len(runs) != 3 || !slices.Equal([]E(runs[0]), []E{a, a}) || !slices.Equal([]E(runs[1]), []E{b}) || !slices.Equal([]E(runs[2]), []E{c, c}) {
		t.Errorf("ChunkBy = %v", runs)
	}

	pairs := ZipLongest(S{a, b}, S{c}, e)
	if len(pairs) != 2 || pairs[0] != [2]E{a, c} || pairs[1] != [2]E{b, e} {
		t.Errorf("ZipLongest = %v", pairs)
	}

	if got := GetOr(map[E]E{a: b}, a, c); got != b {
		t.Errorf("GetOr(hit) = %v, want %v", got, b)
	}
	if got := GetOr(map[E]E{a: b}, d, c); got != c {
		t.Errorf("GetOr(miss) = %v, want %v", got, c)
	}

	if !slices.Equal(input, original) {
		t.Errorf("the input changed: %v, was %v", input, original)
	}

	var mapped S = Transform(slices.Clone(input), func(E) E { return d })
	equalSlice(t, "Transform", []E(mapped), []E{d, d, d, d, d})
}

func armsBoth[E cmp.Ordered](t *testing.T, name string, vs [5]E) {
	t.Run(name, func(t *testing.T) { checkArms[[]E](t, vs) })
	t.Run(name+" list", func(t *testing.T) { checkArms[list[E]](t, vs) })
}

func TestEveryElementType(t *testing.T) {
	armsBoth(t, "int", [5]int{-2, -1, 0, 1, math.MaxInt})
	armsBoth(t, "int8", [5]int8{math.MinInt8, -1, 0, 1, math.MaxInt8})
	armsBoth(t, "int16", [5]int16{math.MinInt16, -1, 0, 1, math.MaxInt16})
	armsBoth(t, "int32", [5]int32{math.MinInt32, -1, 0, 1, math.MaxInt32})
	armsBoth(t, "int64", [5]int64{math.MinInt64, -1, 0, 1, math.MaxInt64})
	armsBoth(t, "uint", [5]uint{0, 1, 2, 3, math.MaxUint})
	armsBoth(t, "uint8", [5]uint8{0, 1, 2, 3, math.MaxUint8})
	armsBoth(t, "uint16", [5]uint16{0, 1, 2, 3, math.MaxUint16})
	armsBoth(t, "uint32", [5]uint32{0, 1, 2, 3, math.MaxUint32})
	armsBoth(t, "uint64", [5]uint64{0, 1, 2, 3, math.MaxUint64})
	armsBoth(t, "uintptr", [5]uintptr{0, 1, 2, 3, ^uintptr(0)})
	armsBoth(t, "float32", [5]float32{float32(math.Inf(-1)), -1.5, 0, 0.5, math.MaxFloat32})
	armsBoth(t, "float64", [5]float64{math.Inf(-1), -1.5, 0, 0.5, math.MaxFloat64})
	armsBoth(t, "string", [5]string{"", "a", "ab", "b", "é"})
	armsBoth(t, "celsius", [5]celsius{-273.15, -1, 0, 1, 100})
	armsBoth(t, "id", [5]id{-2, -1, 0, 1, 2})
	armsBoth(t, "word", [5]word{"a", "b", "c", "d", "e"})
}

// One concrete defined type through everything constrained by ~[]E: each
// result must be that defined type, which the assignments below enforce at
// compile time.
func TestDefinedSliceTypeComesBack(t *testing.T) {
	vs := Ints{3, 1, 2}
	var (
		dist  Ints = Distinct(vs)
		merge Ints = Merge(Ints{1}, Ints{2})
		small Ints = Smallest(vs, 1)
		large Ints = Largest(vs, 1)
		take  Ints = TakeWhile(vs, func(int) bool { return true })
		drop  Ints = DropWhile(vs, func(int) bool { return true })
		trans Ints = Transform(Ints{1}, func(v int) int { return v })
	)
	for name, got := range map[string]Ints{"Distinct": dist, "Merge": merge, "Smallest": small, "Largest": large, "TakeWhile": take, "Transform": trans} {
		if len(got) == 0 {
			t.Errorf("%s came back empty", name)
		}
	}
	if len(drop) != 0 {
		t.Errorf("DropWhile = %v, want empty", drop)
	}
	for run := range Windows(vs, 2) {
		var _ Ints = run
	}
	for run := range ChunkBy(vs, func(a, b int) bool { return a == b }) {
		var _ Ints = run
	}
	if got := At(idList{1, 2}, -1); reflect.TypeOf(got) != reflect.TypeFor[id]() || got != 2 {
		t.Errorf("At(idList) = %v (%T)", got, got)
	}
	if got := NthElement(idList{2, 1, 3}, 1); got != 2 {
		t.Errorf("NthElement(idList) = %v", got)
	}
	if got := ZipLongest(idList{1}, idList{}, 9); got[0] != [2]id{1, 9} {
		t.Errorf("ZipLongest(idList) = %v", got)
	}
	if got := GetOr(Names{"a": 1}, "b", 7); got != 7 {
		t.Errorf("GetOr(Names) = %d", got)
	}
	var nilNames Names
	if got := GetOr(nilNames, "a", 7); got != 7 {
		t.Errorf("GetOr(nil Names) = %d", got)
	}
	if got := Count(vs, 3); got != 1 {
		t.Errorf("Count(Ints) = %d", got)
	}
	if got := CountFunc(vs, func(v int) bool { return v > 1 }); got != 2 {
		t.Errorf("CountFunc(Ints) = %d", got)
	}
	if got := Counter(vs); got[2] != 1 {
		t.Errorf("Counter(Ints) = %v", got)
	}
	if got := GroupBy(vs, func(v int) int { return v % 2 }); len(got[1]) != 2 {
		t.Errorf("GroupBy(Ints) = %v", got)
	}
	if yes, no := Partition(vs, func(v int) bool { return v > 1 }); len(yes) != 2 || len(no) != 1 {
		t.Errorf("Partition(Ints) = %v, %v", yes, no)
	}
}

// Elements no ordering can take: functions constrained by any and by
// comparable accept them.
func TestUnorderedElementTypes(t *testing.T) {
	type point struct{ x, y int }
	p, q := point{1, 2}, point{3, 4}
	points := []point{p, q, p}
	if got := Count(points, p); got != 2 {
		t.Errorf("Count(point) = %d", got)
	}
	if got := Counter(points); got[q] != 1 || got[p] != 2 {
		t.Errorf("Counter(point) = %v", got)
	}
	if got := Distinct(points); !slices.Equal(got, []point{p, q}) {
		t.Errorf("Distinct(point) = %v", got)
	}

	one, two := new(int), new(int)
	if got := Distinct([]*int{one, two, one}); len(got) != 2 || got[0] != one || got[1] != two {
		t.Errorf("Distinct(pointers) kept %d", len(got))
	}
	if got := Count([]bool{true, false, true}, true); got != 2 {
		t.Errorf("Count(bool) = %d", got)
	}
	if got := Count([]any{1, "1", 1.0, 1}, any(1)); got != 2 {
		t.Errorf("Count(any) = %d", got)
	}
	if got := Count([][2]int{{1, 2}, {1, 2}, {2, 1}}, [2]int{1, 2}); got != 2 {
		t.Errorf("Count(array) = %d", got)
	}

	// any: elements with no comparison at all.
	funcs := []func() int{func() int { return 1 }, func() int { return 2 }}
	if got := At(funcs, -1)(); got != 2 {
		t.Errorf("At(funcs) = %d", got)
	}
	matrices := [][]int{{1}, {2, 3}, {}}
	if got := CountFunc(matrices, func(m []int) bool { return len(m) > 0 }); got != 2 {
		t.Errorf("CountFunc(slices) = %d", got)
	}
	long, short := Partition(matrices, func(m []int) bool { return len(m) > 1 })
	if len(long) != 1 || len(short) != 2 {
		t.Errorf("Partition(slices) = %v, %v", long, short)
	}
	if got := len(TakeWhile(matrices, func(m []int) bool { return len(m) > 0 })); got != 2 {
		t.Errorf("TakeWhile(slices) took %d", got)
	}
	if got := len(DropWhile(matrices, func(m []int) bool { return len(m) > 0 })); got != 1 {
		t.Errorf("DropWhile(slices) left %d", got)
	}
	if got := GroupBy(matrices, func(m []int) int { return len(m) }); len(got) != 3 {
		t.Errorf("GroupBy(slices) = %v", got)
	}
	if got := ZipLongest(matrices[:1], nil, []int{9}); len(got) != 1 || got[0][1][0] != 9 {
		t.Errorf("ZipLongest(slices) = %v", got)
	}
	windows := 0
	for range Windows(matrices, 2) {
		windows++
	}
	if windows != 2 {
		t.Errorf("Windows(slices) = %d windows", windows)
	}
	runs := 0
	for range ChunkBy(matrices, func(a, b []int) bool { return len(a) < len(b) }) {
		runs++
	}
	if runs != 2 {
		t.Errorf("ChunkBy(slices) = %d runs", runs)
	}
	Transform(matrices, func(m []int) []int { return nil })
	if matrices[0] != nil {
		t.Errorf("Transform(slices) left %v", matrices[0])
	}
	if got := GetOr(map[point][]int{p: {1}}, q, []int{9}); got[0] != 9 {
		t.Errorf("GetOr(slice values) = %v", got)
	}
}

// The Concern row "input": a Go caller holding a lazy sequence collects it
// first; At reads by position, so the only inputs are sized ones.
func TestAtWhatItReturnsIsACopy(t *testing.T) {
	vs := []int{1, 2, 3}
	got := At(vs, 1)
	got = 99
	_ = got
	if vs[1] != 2 {
		t.Errorf("writing At's result changed the input: %v", vs)
	}
}

func TestAtPanicsNamingTheIndex(t *testing.T) {
	tests := []struct {
		name string
		s    []int
		i    int
	}{
		{"past the end", []int{1, 2, 3}, 3},
		{"below the start", []int{1, 2, 3}, -4},
		{"empty, zero", []int{}, 0},
		{"empty, minus one", nil, -1},
		{"largest index", []int{1, 2, 3}, math.MaxInt},
		{"smallest index", []int{1, 2, 3}, math.MinInt},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			text := checkPanics(t, "At", func() { At(tt.s, tt.i) })
			if want := fmt.Sprint(tt.i); !strings.Contains(text, want) {
				t.Errorf("the panic %q does not name index %s", text, want)
			}
		})
	}
}

func TestAtEveryPosition(t *testing.T) {
	vs := []int{10, 20, 30, 40}
	for i := range vs {
		if got := At(vs, i); got != vs[i] {
			t.Errorf("At(%d) = %d", i, got)
		}
		if got := At(vs, i-len(vs)); got != vs[i] {
			t.Errorf("At(%d) = %d", i-len(vs), got)
		}
	}
}

func TestCountAndCounterEmpty(t *testing.T) {
	var none []int
	if got := Count(none, 1); got != 0 {
		t.Errorf("Count(nil) = %d", got)
	}
	if got := CountFunc(none, func(int) bool { return true }); got != 0 {
		t.Errorf("CountFunc(nil) = %d", got)
	}
	if got := Counter(none); got == nil || len(got) != 0 {
		t.Errorf("Counter(nil) = %v (nil: %v), want an empty non-nil map", got, got == nil)
	}
	if got := Counter([]int{}); got == nil || len(got) != 0 {
		t.Errorf("Counter(empty) = %v", got)
	}
}

// The language's own ==: a NaN equals nothing, the two zeroes are one value.
func TestCountAndCounterFloats(t *testing.T) {
	nan, negZero := math.NaN(), math.Copysign(0, -1)
	if got := Count([]float64{nan, nan}, nan); got != 0 {
		t.Errorf("Count(NaN) = %d, want 0", got)
	}
	if got := Count([]float64{0, negZero, 1}, 0); got != 2 {
		t.Errorf("Count(0) = %d, want 2", got)
	}
	if got := Count([]float64{0, negZero}, negZero); got != 2 {
		t.Errorf("Count(-0) = %d, want 2", got)
	}
	if got := CountFunc([]float64{nan, 1}, func(v float64) bool { return v != v }); got != 1 {
		t.Errorf("CountFunc(isNaN) = %d, want 1", got)
	}
	counts := Counter([]float64{nan, nan, 0, negZero})
	if len(counts) != 3 {
		t.Errorf("Counter = %v, want a key per NaN and one for both zeroes", counts)
	}
	if counts[0] != 2 {
		t.Errorf("Counter[0] = %d, want 2", counts[0])
	}
}

// Everything that documents leaving its input alone, over a shape where
// a modification would show.
func TestInputsLeftUnmodified(t *testing.T) {
	pass := func(v int) bool { return v != 5 }
	key := func(v int) int { return v % 2 }
	same := func(a, b int) bool { return a <= b }
	calls := map[string]func(vs, other []int){
		"Count":      func(vs, _ []int) { Count(vs, 1) },
		"CountFunc":  func(vs, _ []int) { CountFunc(vs, pass) },
		"Counter":    func(vs, _ []int) { Counter(vs) },
		"At":         func(vs, _ []int) { At(vs, -1) },
		"Distinct":   func(vs, _ []int) { Distinct(vs) },
		"Partition":  func(vs, _ []int) { Partition(vs, pass) },
		"TakeWhile":  func(vs, _ []int) { TakeWhile(vs, pass) },
		"DropWhile":  func(vs, _ []int) { DropWhile(vs, pass) },
		"GroupBy":    func(vs, _ []int) { GroupBy(vs, key) },
		"Merge":      func(vs, o []int) { Merge(vs, o) },
		"Smallest":   func(vs, _ []int) { Smallest(vs, 3) },
		"Largest":    func(vs, _ []int) { Largest(vs, 3) },
		"Smallest+":  func(vs, _ []int) { Smallest(vs, len(vs)+1) },
		"Largest+":   func(vs, _ []int) { Largest(vs, len(vs)+1) },
		"ZipLongest": func(vs, o []int) { ZipLongest(vs, o, 0) },
		"Windows": func(vs, _ []int) {
			for range Windows(vs, 2) {
			}
		},
		"ChunkBy": func(vs, _ []int) {
			for range ChunkBy(vs, same) {
			}
		},
	}
	for name, call := range calls {
		t.Run(name, func(t *testing.T) {
			vs := []int{5, 3, 9, 1, 3, 7, 2}
			other := []int{9, 1, 3}
			wantVs, wantOther := slices.Clone(vs), slices.Clone(other)
			call(vs, other)
			if !slices.Equal(vs, wantVs) || !slices.Equal(other, wantOther) {
				t.Errorf("%s changed its input: %v, %v", name, vs, other)
			}
		})
	}
}

// A slice with spare capacity: what an append to the result could reach.
func spareCapacity() []int {
	backing := []int{1, 2, 3, 100, 101, 102, 103, 104}
	return backing[:3]
}

// Views of the same array: a write through one is visible through the
// input and through the next window, and an append allocates.
func TestWindowsAndChunkByViews(t *testing.T) {
	vs := spareCapacity()
	backing := vs[:8]
	before := slices.Clone(backing)
	var windows [][]int
	for w := range Windows(vs, 2) {
		if cap(w) != len(w) {
			t.Errorf("window cap = %d, want %d", cap(w), len(w))
		}
		windows = append(windows, w)
	}
	windows[0][1] = 50
	if vs[1] != 50 || windows[1][0] != 50 {
		t.Errorf("a write through one window was not seen: %v, %v", vs, windows)
	}
	windows[0][1] = 2 // put it back

	extended := append(windows[len(windows)-1], 999)
	extended[0] = -1 // writes the new array, if it really is one
	if !slices.Equal(backing, before) {
		t.Errorf("an append to the last window reached the caller's array: %v", backing)
	}

	var runs [][]int
	for r := range ChunkBy(vs, func(a, b int) bool { return a+1 == b && b != 3 }) {
		if cap(r) != len(r) {
			t.Errorf("run cap = %d, want %d", cap(r), len(r))
		}
		runs = append(runs, r)
	}
	if len(runs) != 2 || !slices.Equal(runs[0], []int{1, 2}) || !slices.Equal(runs[1], []int{3}) {
		t.Fatalf("runs = %v", runs)
	}
	runs[0][0] = 77
	if vs[0] != 77 {
		t.Errorf("a run does not alias the input: %v", vs)
	}
	runs[0][0] = 1
	_ = append(runs[0], 999)
	if !slices.Equal(backing, before) {
		t.Errorf("an append to a run reached the caller's array: %v", backing)
	}
}

// The results documented as new slices share nothing with the inputs.
func TestNewSlicesDoNotAlias(t *testing.T) {
	vs := []int{3, 1, 2}
	check := func(name string, got []int) {
		t.Helper()
		if len(got) == 0 {
			t.Fatalf("%s came back empty", name)
		}
		got[0] = 42
		if !slices.Equal(vs, []int{3, 1, 2}) {
			t.Errorf("writing %s's result reached the input: %v", name, vs)
			vs = []int{3, 1, 2}
		}
	}
	check("Distinct", Distinct(vs))
	check("Merge(vs, nil)", Merge(vs, nil))
	check("Merge(nil, vs)", Merge(nil, vs))
	check("Smallest", Smallest(vs, 2))
	check("Smallest(all)", Smallest(vs, 3))
	check("Largest", Largest(vs, 2))
	check("Largest(all)", Largest(vs, 3))
	yes, no := Partition(vs, func(v int) bool { return v > 1 })
	check("Partition kept", yes)
	check("Partition rest", no)
	groups := GroupBy(vs, func(v int) int { return v })
	check("GroupBy", groups[3])
}

// Transform hands back the caller's own array.
func TestTransformWritesThroughTheCallersArray(t *testing.T) {
	vs := []int{1, 2}
	got := Transform(vs, func(v int) int { return v * 2 })
	if &got[0] != &vs[0] {
		t.Error("Transform returned a different array")
	}
	if !slices.Equal(vs, []int{2, 4}) {
		t.Errorf("the caller's slice is %v", vs)
	}
	var none []int
	if got := Transform(none, func(v int) int { return v }); got != nil {
		t.Errorf("Transform(nil) = %v, want it back unchanged", got)
	}
	empty := []int{}
	if got := Transform(empty, func(v int) int { return v }); got == nil || len(got) != 0 {
		t.Errorf("Transform(empty) = %v", got)
	}
}

// Windows reads len(vs)-n+1 windows, and rejects a bad size at the call,
// before anything is iterated.
func TestWindowsRejectsABadSizeAtTheCall(t *testing.T) {
	for _, n := range []int{0, -1, math.MinInt} {
		text := checkPanics(t, fmt.Sprintf("Windows(n=%d)", n), func() { Windows([]int{1, 2}, n) })
		if !strings.Contains(text, fmt.Sprint(n)) {
			t.Errorf("the panic %q does not name size %d", text, n)
		}
	}
}

func TestPartitionEmptyGroups(t *testing.T) {
	kept, rest := Partition([]int{1, 2}, func(int) bool { return true })
	if !slices.Equal(kept, []int{1, 2}) || len(rest) != 0 || rest != nil {
		t.Errorf("all kept: %v, %v (rest nil: %v)", kept, rest, rest == nil)
	}
	kept, rest = Partition([]int{1, 2}, func(int) bool { return false })
	if len(kept) != 0 || kept != nil || !slices.Equal(rest, []int{1, 2}) {
		t.Errorf("none kept: %v, %v (kept nil: %v)", kept, rest, kept == nil)
	}
	kept, rest = Partition([]int(nil), func(int) bool { return true })
	if kept != nil || rest != nil {
		t.Errorf("nil input: %v, %v, want two nils", kept, rest)
	}
}

func TestZipLongestEmptyIsNotNil(t *testing.T) {
	if got := ZipLongest[[]int](nil, nil, 0); got == nil || len(got) != 0 {
		t.Errorf("ZipLongest(nil, nil) = %v", got)
	}
	if got := Merge[[]int](nil, nil); got == nil || len(got) != 0 {
		t.Errorf("Merge(nil, nil) = %v", got)
	}
	if got := Distinct[[]int](nil); got == nil || len(got) != 0 {
		t.Errorf("Distinct(nil) = %v", got)
	}
	if got := GroupBy[[]int](nil, func(v int) int { return v }); got == nil || len(got) != 0 {
		t.Errorf("GroupBy(nil) = %v", got)
	}
	if got := Smallest[[]int](nil, 3); got == nil || len(got) != 0 {
		t.Errorf("Smallest(nil) = %v", got)
	}
	if got := Largest[[]int](nil, 3); got == nil || len(got) != 0 {
		t.Errorf("Largest(nil) = %v", got)
	}
}

// Each of ZipLongest's three element positions gets the fill only where a
// side has run out: both orders of length, and a fill that matches nothing.
func TestZipLongestFillOnlyWhereShort(t *testing.T) {
	got := ZipLongest([]string{"a"}, []string{"x", "y", "z"}, "-")
	want := [][2]string{{"a", "x"}, {"-", "y"}, {"-", "z"}}
	if !slices.Equal(got, want) {
		t.Errorf("ZipLongest = %v, want %v", got, want)
	}
	if len(ZipLongest([]int{1, 2}, []int{3, 4}, 9)) != 2 {
		t.Error("equal lengths gave the wrong number of pairs")
	}
}

// The order of the groups is the map's, so a test can only ask that the
// set of keys is right and each group is the input filtered by its key.
func TestGroupByGroupsAreTheInputFiltered(t *testing.T) {
	input := []int{5, 2, 8, 3, 9, 4, 1}
	groups := GroupBy(input, func(v int) int { return v % 3 })
	if got := slices.Sorted(maps.Keys(groups)); !slices.Equal(got, []int{0, 1, 2}) {
		t.Errorf("keys = %v", got)
	}
	for key, group := range groups {
		var want []int
		for _, v := range input {
			if v%3 == key {
				want = append(want, v)
			}
		}
		equalSlice(t, fmt.Sprintf("group %d", key), group, want)
	}
}

// A float key is the host's own: every NaN key is a group of its own.
func TestGroupByNaNKeys(t *testing.T) {
	groups := GroupBy([]float64{math.NaN(), math.NaN(), 1}, func(v float64) float64 { return v })
	if len(groups) != 3 {
		t.Errorf("GroupBy gave %d groups, want 3", len(groups))
	}
}

func TestDistinctTheTwoZeroesAreOne(t *testing.T) {
	negZero := math.Copysign(0, -1)
	got := Distinct([]float64{negZero, 0, 1})
	if len(got) != 2 || !math.Signbit(got[0]) || got[1] != 1 {
		t.Errorf("Distinct([-0 0 1]) = %v, want the first zero kept", got)
	}
}

// A slice type of the caller's own comes back as itself, in both groups.
func TestPartitionKeepsTheSliceType(t *testing.T) {
	type scores []int
	var kept, rest scores = Partition(scores{1, 2, 3, 4}, func(v int) bool { return v%2 == 0 })
	if !slices.Equal(kept, scores{2, 4}) || !slices.Equal(rest, scores{1, 3}) {
		t.Errorf("Partition of scores = %v, %v", kept, rest)
	}
}
