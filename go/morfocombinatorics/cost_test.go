package morfocombinatorics

import (
	"math"
	"slices"
	"testing"
)

// The cost rows of docs/modules/combinatorics.md. Nothing here reads a clock.

const runs = 10

var sink []int

func ascending(n int) []int {
	s := make([]int, n)
	for i := range s {
		s[i] = i
	}
	return s
}

func binomial(n, r int) int {
	if r > n {
		return 0
	}
	c := 1
	for i := range r {
		c = c * (n - i) / (i + 1)
	}
	return c
}

func falling(n, r int) int {
	c := 1
	for i := range r {
		c *= n - i
	}
	return c
}

// One selection per item is all the per-item allocation there is: the rest
// is a fixed startup that does not grow with the count of items.
func TestCostOneAllocationPerItem(t *testing.T) {
	allocsOf := func(seq func(func([]int) bool)) float64 {
		return testing.AllocsPerRun(runs, func() {
			for s := range seq {
				sink = s
			}
		})
	}
	const r = 3
	c8, c10 := binomial(8, r), binomial(10, r)
	cDelta := allocsOf(Combinations(ascending(10), r)) - allocsOf(Combinations(ascending(8), r))
	if cDelta != float64(c10-c8) {
		t.Errorf("Combinations: %v more allocations for %d more items", cDelta, c10-c8)
	}
	p6, p8 := falling(6, r), falling(8, r)
	pDelta := allocsOf(Permutations(ascending(8), r)) - allocsOf(Permutations(ascending(6), r))
	if pDelta != float64(p8-p6) {
		t.Errorf("Permutations: %v more allocations for %d more items", pDelta, p8-p6)
	}
}

// The bookkeeping is the input's size, once; breaking after one item
// leaves it at that, whatever the item count would have been.
func TestCostBreakingEarlyLeavesOnlyTheStartup(t *testing.T) {
	small, large := ascending(8), ascending(64)
	once := func(seq func(func([]int) bool)) float64 {
		return testing.AllocsPerRun(runs, func() {
			for s := range seq {
				sink = s
				break
			}
		})
	}
	if a, b := once(Combinations(small, 4)), once(Combinations(large, 4)); a != b {
		t.Errorf("Combinations: a break cost %v and %v allocations", a, b)
	}
	if a, b := once(Permutations(small, 4)), once(Permutations(large, 4)); a != b {
		t.Errorf("Permutations: a break cost %v and %v allocations", a, b)
	}
}

func TestCostNextPrevAllocateNothing(t *testing.T) {
	vs := ascending(16)
	if got := testing.AllocsPerRun(runs, func() { NextPermutation(vs) }); got != 0 {
		t.Errorf("NextPermutation made %v allocations", got)
	}
	if got := testing.AllocsPerRun(runs, func() { PrevPermutation(vs) }); got != 0 {
		t.Errorf("PrevPermutation made %v allocations", got)
	}
}

// Amortized O(1) swaps per call, counted as the elements each step moved:
// over the whole walk, a constant per arrangement, not one that grows
// with the length.
func TestCostStepsAreAmortizedConstant(t *testing.T) {
	const bound = 2 * math.E // positions moved per step over a complete walk
	for _, n := range []int{5, 6, 7, 8} {
		vs := ascending(n)
		before := slices.Clone(vs)
		moved, steps := 0, 0
		for NextPermutation(vs) {
			steps++
			for i := range vs {
				if vs[i] != before[i] {
					moved++
				}
			}
			copy(before, vs)
		}
		if steps != falling(n, n)-1 {
			t.Fatalf("n=%d: %d steps", n, steps)
		}
		if avg := float64(moved) / float64(steps); avg > bound {
			t.Errorf("n=%d: %.2f positions moved per step, want at most %.2f", n, avg, bound)
		}
	}
}

// O(r) per item is the one selection above; the input is read, never written.
func TestCostInputIsNotWritten(t *testing.T) {
	input := ascending(6)
	want := slices.Clone(input)
	for range Combinations(input, 3) {
	}
	for range Permutations(input, 3) {
	}
	if !slices.Equal(input, want) {
		t.Errorf("the input changed: %v", input)
	}
}
