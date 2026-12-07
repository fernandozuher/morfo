//go:build morfo_local

// Package local holds the measurements that need real time, so they are
// not part of `go test ./...`. Run them, alone on a quiet machine, with
//
//	go test -tags morfo_local -v ./internal/local
//
// Each case times the work at n and at 2n (best of several rounds) and
// asserts only the shape of the growth: a cost the docs promise and a
// comparison count could not reach, because a built-in < or == cannot be
// hooked (docs/modules/search.md, sets.md and the nth_element row).
package local

import (
	"math"
	"math/rand/v2"
	"slices"
	"testing"
	"time"

	mc "github.com/fernandozuher/morfo/go/morfocollections"
	mm "github.com/fernandozuher/morfo/go/morfomath"
	ms "github.com/fernandozuher/morfo/go/morfosearch"
	mt "github.com/fernandozuher/morfo/go/morfosets"
)

const rounds = 5

func best(f func()) time.Duration {
	bestSoFar := time.Duration(1<<63 - 1)
	for range rounds {
		start := time.Now()
		f()
		if d := time.Since(start); d < bestSoFar {
			bestSoFar = d
		}
	}
	return bestSoFar
}

// ratio is the time at n over the time at n/2.
func ratio(t *testing.T, what string, sizes [2]int, f func(n int)) float64 {
	t.Helper()
	first := best(func() { f(sizes[0]) })
	second := best(func() { f(sizes[1]) })
	r := float64(second) / float64(first)
	t.Logf("%s: n=%d %v, n=%d %v, ratio %.2f", what, sizes[0], first, sizes[1], second, r)
	return r
}

func random(n int) []int {
	r := rand.New(rand.NewPCG(1, 2))
	s := make([]int, n)
	for i := range s {
		s[i] = r.IntN(n)
	}
	return s
}

func organPipe(n int) []int {
	s := make([]int, n)
	for i := range s {
		s[i] = min(i, n-i)
	}
	return s
}

// medianOfThreeKiller is Musser's construction, n rounded to a multiple of 4.
func medianOfThreeKiller(n int) []int {
	n -= n % 4
	k := n / 2
	s := make([]int, n)
	for i := 1; i <= k; i++ {
		if i%2 == 1 {
			s[i-1], s[i] = i, k+i
		}
		s[k+i-1] = 2 * i
	}
	return s
}

// O(n) on average and never quadratic: a quadratic walk on the killer
// input would give a ratio near 4; a linear or n log n one, near 2.
func TestNthElementGrowth(t *testing.T) {
	for name, shape := range map[string]func(int) []int{"random": random, "organ pipe": organPipe, "killer": medianOfThreeKiller} {
		sizes := [2]int{1 << 20, 1 << 21}
		f := func(n int) {
			input := shape(n)
			mc.NthElement(input, n/2)
		}
		if r := ratio(t, "NthElement "+name, sizes, f); r > 3 {
			t.Errorf("%s: the time grew %.2f times when n doubled", name, r)
		}
	}
}

func TestSmallestGrowth(t *testing.T) {
	input := map[int][]int{}
	f := func(n int) {
		s, ok := input[n]
		if !ok {
			s = random(n)
			input[n] = s
		}
		mc.Smallest(s, 100)
	}
	if r := ratio(t, "Smallest", [2]int{1 << 20, 1 << 21}, f); r > 3 {
		t.Errorf("the time grew %.2f times when n doubled", r)
	}
}

// O(n·m) worst case and linear in the plain case, without a table.
func TestSearchGrowth(t *testing.T) {
	haystack := make([]int, 1<<22)
	sub := append(make([]int, 100), 1)
	f := func(n int) { ms.Search(haystack[:n], sub) }
	if r := ratio(t, "Search", [2]int{1 << 21, 1 << 22}, f); r > 3 {
		t.Errorf("the time grew %.2f times when n doubled", r)
	}
}

// Mismatch stops at the first difference: constant in n once it is found.
func TestMismatchStopsEarly(t *testing.T) {
	a := make([]int, 1<<22)
	b := make([]int, 1<<22)
	b[10] = 1
	f := func(n int) { ms.Mismatch(a[:n], b[:n]) }
	if r := ratio(t, "Mismatch", [2]int{1 << 21, 1 << 22}, f); r > 3 {
		t.Errorf("the time grew %.2f times when n doubled", r)
	}
}

// O(min(|s|, |other|)) lookups: a small s against a growing other stays flat.
func TestSetPredicatesWalkTheSmallerSet(t *testing.T) {
	build := func(n int) map[int]struct{} {
		out := make(map[int]struct{}, n)
		for i := range n {
			out[i] = struct{}{}
		}
		return out
	}
	small := build(8)
	bigger, biggest := build(1<<20), build(1<<21)
	f := func(other map[int]struct{}) { mt.IsSubset(small, other); mt.IsDisjoint(small, other) }
	first := best(func() { f(bigger) })
	second := best(func() { f(biggest) })
	t.Logf("set predicates: %v at 2^20, %v at 2^21", first, second)
	if float64(second) > 3*float64(first)+float64(time.Microsecond) {
		t.Errorf("a small set grew with the large one: %v, %v", first, second)
	}
}

// The size shortcut: a large set tested against a smaller one returns at once.
func TestIsSubsetSizeShortcut(t *testing.T) {
	large := make(map[int]struct{}, 1<<20)
	for i := range 1 << 20 {
		large[i] = struct{}{}
	}
	small := map[int]struct{}{}
	d := best(func() { mt.IsSubset(large, small) })
	t.Logf("IsSubset(2^20, 0): %v", d)
	if d > time.Millisecond {
		t.Errorf("IsSubset took %v; the shortcut did not fire", d)
	}
}

// Gcd stops when the running value reaches 1.
func TestGcdStopsAtOne(t *testing.T) {
	values := append([]int{2, 3}, slices.Repeat([]int{6}, 1<<22)...)
	f := func(n int) { mm.Gcd(values[:n]) }
	if r := ratio(t, "Gcd", [2]int{1 << 21, 1 << 22}, f); r > 3 {
		t.Errorf("the time grew %.2f times when n doubled", r)
	}
}

// One pass: the merge of two sorted runs is linear.
func TestMergeGrowth(t *testing.T) {
	a := make([]int, 1<<21)
	b := make([]int, 1<<21)
	for i := range a {
		a[i] = 2 * i
		b[i] = 2*i + 1
	}
	f := func(n int) { mc.Merge(a[:n], b[:n]) }
	if r := ratio(t, "Merge", [2]int{1 << 20, 1 << 21}, f); r > 3 {
		t.Errorf("the time grew %.2f times when n doubled", r)
	}
}

// math.md: the saturating pair is one comparison and one operation. Held
// against the same comparison written out for int64: a search for the
// type's bounds at each call was some twenty times that.
func TestSaturatingPairIsAComparisonAndAnOperation(t *testing.T) {
	const n = 1 << 24
	var sink int64
	written := best(func() {
		acc := int64(0)
		for i := range int64(n) {
			b := i&1023 - 300
			switch {
			case b > 0 && acc > math.MaxInt64-b:
				acc = math.MaxInt64
			case b < 0 && acc < math.MinInt64-b:
				acc = math.MinInt64
			default:
				acc += b
			}
		}
		sink += acc
	})
	added := best(func() {
		acc := int64(0)
		for i := range int64(n) {
			acc = mm.SaturatingAdd(acc, i&1023-300)
		}
		sink += acc
	})
	subtracted := best(func() {
		acc := int64(0)
		for i := range int64(n) {
			acc = mm.SaturatingSub(acc, 300-i&1023)
		}
		sink += acc
	})
	t.Logf("2^24 steps: written out %v, SaturatingAdd %v, SaturatingSub %v (%d)", written, added, subtracted, sink)
	if most := 6*written + time.Millisecond; added > most || subtracted > most {
		t.Errorf("the pair took %v and %v where the comparison written out took %v", added, subtracted, written)
	}
}
