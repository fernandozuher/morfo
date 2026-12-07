package morfocollections

import (
	"fmt"
	"iter"
	"slices"
	"strconv"
	"strings"
	"testing"
)

// once is a sequence that may be walked one time only, and counts it.
type once struct {
	values []int
	walks  int
}

func (o *once) seq(yield func(int) bool) {
	o.walks++
	if o.walks > 1 {
		panic("the sequence was walked twice")
	}
	for _, v := range o.values {
		if !yield(v) {
			return
		}
	}
}

// The eight accumulator types of the arities, each with its own expected
// answer over the values 3, 1, 2.
type (
	folded struct{ sum int }
)

var (
	addInt     = func(a, v int) int { return a + v }
	joinString = func(a string, v int) string { return a + strconv.Itoa(v) }
	addFloat   = func(a float64, v int) float64 { return a + float64(v)/2 }
	appendInt  = func(a []int, v int) []int { return append(a, v*10) }
	anyOdd     = func(a bool, v int) bool { return a || v%2 == 1 }
	addInt64   = func(a int64, v int) int64 { return a + int64(v)*1_000_000_000_000 }
	addByte    = func(a uint8, v int) uint8 { return a + uint8(v)*100 }
	addFolded  = func(a folded, v int) folded { return folded{a.sum + v} }
)

func values() *once { return &once{values: []int{3, 1, 2}} }

const (
	wantSumAdded = 106
	wantJoined   = "x312"
	wantHalves   = 3.0
	wantLastByte = uint8(88)
	wantMillions = int64(6_000_000_000_001)
	seedMillion  = int64(1)
	seedJoin     = "x"
	seedSum      = 100
	seedByte     = uint8(0)
)

func checkAll(t *testing.T, o *once, a int, b string, rest ...any) {
	t.Helper()
	if o.walks != 1 {
		t.Errorf("the sequence was walked %d times, want once", o.walks)
	}
	if a != wantSumAdded {
		t.Errorf("first fold = %d, want %d", a, wantSumAdded)
	}
	if b != wantJoined {
		t.Errorf("second fold = %q, want %q", b, wantJoined)
	}
	want := []any{wantHalves, []int{30, 10, 20}, true, wantMillions, wantLastByte, folded{6}}
	for i, got := range rest {
		if fmt.Sprint(got) != fmt.Sprint(want[i]) {
			t.Errorf("fold %d = %v, want %v", i+3, got, want[i])
		}
	}
}

// One accumulator type per fold, each the arity's own: the results come
// back positionally, each in its own type.
func TestReduceManyEveryArity(t *testing.T) {
	t.Run("2", func(t *testing.T) {
		o := values()
		a, b := ReduceMany2(o.seq, addInt, seedSum, joinString, seedJoin)
		checkAll(t, o, a, b)
	})
	t.Run("3", func(t *testing.T) {
		o := values()
		a, b, c := ReduceMany3(o.seq, addInt, seedSum, joinString, seedJoin, addFloat, 0.0)
		checkAll(t, o, a, b, c)
	})
	t.Run("4", func(t *testing.T) {
		o := values()
		a, b, c, d := ReduceMany4(o.seq, addInt, seedSum, joinString, seedJoin, addFloat, 0.0, appendInt, []int(nil))
		checkAll(t, o, a, b, c, d)
	})
	t.Run("5", func(t *testing.T) {
		o := values()
		a, b, c, d, e := ReduceMany5(o.seq, addInt, seedSum, joinString, seedJoin, addFloat, 0.0, appendInt, []int(nil), anyOdd, false)
		checkAll(t, o, a, b, c, d, e)
	})
	t.Run("6", func(t *testing.T) {
		o := values()
		a, b, c, d, e, f := ReduceMany6(o.seq, addInt, seedSum, joinString, seedJoin, addFloat, 0.0, appendInt, []int(nil), anyOdd, false, addInt64, seedMillion)
		checkAll(t, o, a, b, c, d, e, f)
	})
	t.Run("7", func(t *testing.T) {
		o := values()
		a, b, c, d, e, f, g := ReduceMany7(o.seq, addInt, seedSum, joinString, seedJoin, addFloat, 0.0, appendInt, []int(nil), anyOdd, false, addInt64, seedMillion, addByte, seedByte)
		checkAll(t, o, a, b, c, d, e, f, g)
	})
	t.Run("8", func(t *testing.T) {
		o := values()
		a, b, c, d, e, f, g, h := ReduceMany8(o.seq, addInt, seedSum, joinString, seedJoin, addFloat, 0.0, appendInt, []int(nil), anyOdd, false, addInt64, seedMillion, addByte, seedByte, addFolded, folded{})
		checkAll(t, o, a, b, c, d, e, f, g, h)
	})
}

// Empty input: every arity hands its seeds back, with no fold called.
func TestReduceManyEmptyReturnsTheSeeds(t *testing.T) {
	none := slices.Values[[]int](nil)
	never := func(a, _ int) int { panic("an operation ran over an empty sequence") }
	check := func(got []int) {
		t.Helper()
		for i, v := range got {
			if v != i+1 {
				t.Errorf("seed %d came back as %d", i+1, v)
			}
		}
	}
	a2, b2 := ReduceMany2(none, never, 1, never, 2)
	check([]int{a2, b2})
	a3, b3, c3 := ReduceMany3(none, never, 1, never, 2, never, 3)
	check([]int{a3, b3, c3})
	a4, b4, c4, d4 := ReduceMany4(none, never, 1, never, 2, never, 3, never, 4)
	check([]int{a4, b4, c4, d4})
	a5, b5, c5, d5, e5 := ReduceMany5(none, never, 1, never, 2, never, 3, never, 4, never, 5)
	check([]int{a5, b5, c5, d5, e5})
	a6, b6, c6, d6, e6, f6 := ReduceMany6(none, never, 1, never, 2, never, 3, never, 4, never, 5, never, 6)
	check([]int{a6, b6, c6, d6, e6, f6})
	a7, b7, c7, d7, e7, f7, g7 := ReduceMany7(none, never, 1, never, 2, never, 3, never, 4, never, 5, never, 6, never, 7)
	check([]int{a7, b7, c7, d7, e7, f7, g7})
	a8, b8, c8, d8, e8, f8, g8, h8 := ReduceMany8(none, never, 1, never, 2, never, 3, never, 4, never, 5, never, 6, never, 7, never, 8)
	check([]int{a8, b8, c8, d8, e8, f8, g8, h8})
}

// tracer gives folds that record which ran on which element: per element,
// every fold in argument order, and in the input's order across elements.
type tracer struct{ log []string }

func (tr *tracer) op(name string) func(string, int) string {
	return func(acc string, v int) string {
		tr.log = append(tr.log, fmt.Sprintf("%s%d", name, v))
		return acc + name
	}
}

func TestReduceManyEvaluationOrder(t *testing.T) {
	input := []int{4, 7}
	want := func(names string) []string {
		var out []string
		for _, v := range input {
			for _, name := range names {
				out = append(out, fmt.Sprintf("%c%d", name, v))
			}
		}
		return out
	}
	s := slices.Values(input)
	tr := &tracer{}
	f := func(name string) (func(string, int) string, string) { return tr.op(name), "" }

	cases := []struct {
		names string
		run   func()
	}{
		{"ab", func() {
			fa, sa := f("a")
			fb, sb := f("b")
			ReduceMany2(s, fa, sa, fb, sb)
		}},
		{"abc", func() {
			ReduceMany3(s, tr.op("a"), "", tr.op("b"), "", tr.op("c"), "")
		}},
		{"abcd", func() {
			ReduceMany4(s, tr.op("a"), "", tr.op("b"), "", tr.op("c"), "", tr.op("d"), "")
		}},
		{"abcde", func() {
			ReduceMany5(s, tr.op("a"), "", tr.op("b"), "", tr.op("c"), "", tr.op("d"), "", tr.op("e"), "")
		}},
		{"abcdef", func() {
			ReduceMany6(s, tr.op("a"), "", tr.op("b"), "", tr.op("c"), "", tr.op("d"), "", tr.op("e"), "", tr.op("f"), "")
		}},
		{"abcdefg", func() {
			ReduceMany7(s, tr.op("a"), "", tr.op("b"), "", tr.op("c"), "", tr.op("d"), "", tr.op("e"), "", tr.op("f"), "", tr.op("g"), "")
		}},
		{"abcdefgh", func() {
			ReduceMany8(s, tr.op("a"), "", tr.op("b"), "", tr.op("c"), "", tr.op("d"), "", tr.op("e"), "", tr.op("f"), "", tr.op("g"), "", tr.op("h"), "")
		}},
	}
	for _, tc := range cases {
		t.Run(tc.names, func(t *testing.T) {
			tr.log = nil
			tc.run()
			if !slices.Equal(tr.log, want(tc.names)) {
				t.Errorf("order = %v, want %v", tr.log, want(tc.names))
			}
		})
	}
}

// A left fold, not a right one: each step sees the previous accumulator.
func TestReduceManyIsALeftFold(t *testing.T) {
	sub := func(a, v int) int { return a - v }
	wrap := func(a string, v int) string { return "(" + a + "-" + strconv.Itoa(v) + ")" }
	a, b := ReduceMany2(slices.Values([]int{1, 2, 3}), sub, 10, wrap, "s")
	if a != 4 {
		t.Errorf("a = %d, want (((10-1)-2)-3) = 4", a)
	}
	if b != "(((s-1)-2)-3)" {
		t.Errorf("b = %q", b)
	}
}

// The sequence stops only when it ends: ReduceMany is total, consumes
// everything, and works over a source that is not a slice.
func TestReduceManyOverALazySource(t *testing.T) {
	yielded := 0
	var source iter.Seq[int] = func(yield func(int) bool) {
		for i := range 1000 {
			yielded++
			if !yield(i) {
				return
			}
		}
	}
	sum, joined := ReduceMany2(source, addInt, 0, func(a string, v int) string {
		if v%500 == 0 {
			return a + strconv.Itoa(v)
		}
		return a
	}, "")
	if yielded != 1000 || sum != 499500 || joined != "0500" {
		t.Errorf("yielded %d, sum %d, joined %q", yielded, sum, joined)
	}
}

// A panic in an operation is the caller's and comes out untouched.
func TestReduceManyPropagatesAPanic(t *testing.T) {
	text := checkPanics(t, "ReduceMany2", func() {
		ReduceMany2(slices.Values([]int{1}), func(a, v int) int { panic("boom") }, 0, addInt, 0)
	})
	if !strings.Contains(text, "boom") {
		t.Errorf("the panic was %q", text)
	}
}
