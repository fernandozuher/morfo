package morfocollections

import (
	"slices"
	"testing"
)

// The cost rows of docs/modules/collections.md, counted: allocations with
// testing.AllocsPerRun and calls with a counting callback, at n and at 2n.
// Nothing here reads a clock.

const runs = 20

var (
	sinkInts  []int
	sinkPairs [][2]int
	sinkMap   map[int][]int
	sinkBool  bool
	sinkInt   int
)

func ascending(n int) []int {
	s := make([]int, n)
	for i := range s {
		s[i] = i
	}
	return s
}

func checkAllocs(t *testing.T, what string, want float64, f func()) {
	t.Helper()
	if got := testing.AllocsPerRun(runs, f); got != want {
		t.Errorf("%s made %v allocations, want %v", what, got, want)
	}
}

func checkAllocsAtMost(t *testing.T, what string, most float64, f func()) {
	t.Helper()
	if got := testing.AllocsPerRun(runs, f); got > most {
		t.Errorf("%s made %v allocations, want at most %v", what, got, most)
	}
}

func TestCostCountAllocatesNothing(t *testing.T) {
	for _, n := range []int{100, 200} {
		vs := ascending(n)
		pred := func(v int) bool { return v%2 == 0 }
		checkAllocs(t, "Count", 0, func() { sinkInt = Count(vs, 3) })
		checkAllocs(t, "CountFunc", 0, func() { sinkInt = CountFunc(vs, pred) })
	}
}

func TestCostCountFuncCallsOncePerElement(t *testing.T) {
	for _, n := range []int{100, 200} {
		calls := 0
		CountFunc(ascending(n), func(int) bool { calls++; return false })
		if calls != n {
			t.Errorf("n=%d: %d predicate calls", n, calls)
		}
	}
}

// O(n·k) operation calls, O(k) space, one traversal.
func TestCostReduceMany(t *testing.T) {
	for _, n := range []int{100, 200} {
		o := &once{values: ascending(n)}
		calls := 0
		op := func(a, _ int) int { calls++; return a }
		ReduceMany8(o.seq, op, 0, op, 0, op, 0, op, 0, op, 0, op, 0, op, 0, op, 0)
		if calls != 8*n {
			t.Errorf("n=%d: %d operation calls, want %d", n, calls, 8*n)
		}
		if o.walks != 1 {
			t.Errorf("n=%d: %d traversals", n, o.walks)
		}
	}
	// No allocation that grows with n: the seeds are held in locals.
	op := func(a, v int) int { return a + v }
	var at100, at200 float64
	vs100, vs200 := slices.Values(ascending(100)), slices.Values(ascending(200))
	at100 = testing.AllocsPerRun(runs, func() { sinkInt, _ = ReduceMany2(vs100, op, 0, op, 0) })
	at200 = testing.AllocsPerRun(runs, func() { sinkInt, _ = ReduceMany2(vs200, op, 0, op, 0) })
	if at100 != at200 {
		t.Errorf("ReduceMany's allocations grew with n: %v, %v", at100, at200)
	}
}

func TestCostTransformAllocatesNothing(t *testing.T) {
	vs := ascending(1000)
	f := func(v int) int { return v }
	checkAllocs(t, "Transform", 0, func() { sinkInts = Transform(vs, f) })
	for _, n := range []int{100, 200} {
		calls := 0
		Transform(ascending(n), func(v int) int { calls++; return v })
		if calls != n {
			t.Errorf("n=%d: %d calls", n, calls)
		}
	}
}

func TestCostPartitionCallsOncePerElement(t *testing.T) {
	for _, n := range []int{100, 200} {
		calls := 0
		Partition(ascending(n), func(int) bool { calls++; return calls%2 == 0 })
		if calls != n {
			t.Errorf("n=%d: %d predicate calls", n, calls)
		}
	}
}

// O(k) predicate calls where k is the prefix; no allocation in any path.
func TestCostTakeWhileDropWhile(t *testing.T) {
	vs := ascending(1000)
	keep := func(v int) bool { return v < 500 }
	all := func(int) bool { return true }
	none := func(int) bool { return false }
	for _, pred := range []func(int) bool{keep, all, none} {
		checkAllocs(t, "TakeWhile", 0, func() { sinkInts = TakeWhile(vs, pred) })
		checkAllocs(t, "DropWhile", 0, func() { sinkInts = DropWhile(vs, pred) })
	}
	for _, k := range []int{0, 50, 100} {
		for name, f := range map[string]func([]int, func(int) bool) []int{
			"TakeWhile": func(s []int, p func(int) bool) []int { return TakeWhile(s, p) },
			"DropWhile": func(s []int, p func(int) bool) []int { return DropWhile(s, p) },
		} {
			calls := 0
			f(ascending(200), func(v int) bool { calls++; return v < k })
			if calls != k+1 {
				t.Errorf("%s, prefix %d: %d predicate calls, want %d", name, k, calls, k+1)
			}
		}
	}
}

// Windows and ChunkBy allocate nothing per item: what they do allocate is
// the same at n and at 2n.
func TestCostLazyViewsDoNotAllocatePerItem(t *testing.T) {
	loopWindows := func(vs []int) func() {
		return func() {
			for w := range Windows(vs, 3) {
				sinkInts = w
			}
		}
	}
	loopRuns := func(vs []int) func() {
		same := func(a, b int) bool { return a == b }
		return func() {
			for r := range ChunkBy(vs, same) {
				sinkInts = r
			}
		}
	}
	for name, loop := range map[string]func([]int) func(){"Windows": loopWindows, "ChunkBy": loopRuns} {
		at1000 := testing.AllocsPerRun(runs, loop(ascending(1000)))
		at2000 := testing.AllocsPerRun(runs, loop(ascending(2000)))
		if at1000 != at2000 || at1000 > 8 {
			t.Errorf("%s allocated %v at n=1000 and %v at n=2000", name, at1000, at2000)
		}
	}
	for _, n := range []int{100, 200} {
		calls := 0
		for range ChunkBy(ascending(n), func(a, b int) bool { calls++; return false }) {
		}
		if calls != n-1 {
			t.Errorf("ChunkBy n=%d: %d predicate calls, want %d", n, calls, n-1)
		}
		items := 0
		for range Windows(ascending(n), 3) {
			items++
		}
		if items != n-2 {
			t.Errorf("Windows n=%d: %d windows", n, items)
		}
	}
}

func TestCostGetOrAllocatesNothing(t *testing.T) {
	m := map[int]int{1: 1}
	var none map[int]int
	checkAllocs(t, "GetOr, hit", 0, func() { sinkInt = GetOr(m, 1, 2) })
	checkAllocs(t, "GetOr, miss", 0, func() { sinkInt = GetOr(m, 3, 2) })
	checkAllocs(t, "GetOr, nil map", 0, func() { sinkInt = GetOr(none, 3, 2) })
}

// One hash set and one new slice: exactly the allocations a hand-written
// reference makes, the slice never regrown.
func TestCostDistinct(t *testing.T) {
	for _, n := range []int{10, 1000, 2000} {
		vs := ascending(n)
		reference := func() {
			seen := make(map[int]struct{}, n)
			kept := make([]int, 0, n)
			for _, v := range vs {
				seen[v] = struct{}{}
				kept = append(kept, v)
			}
			sinkInts = kept
		}
		want := testing.AllocsPerRun(runs, reference)
		if got := testing.AllocsPerRun(runs, func() { sinkInts = Distinct(vs) }); got > want {
			t.Errorf("n=%d: Distinct made %v allocations, the reference makes %v", n, got, want)
		}
		if got := Distinct(vs); cap(got) != n {
			t.Errorf("n=%d: Distinct's slice has capacity %d", n, cap(got))
		}
	}
}

// What Counter sets aside grows with the keys, not with the values: room
// for a key per value was thousands of allocations here, for ten keys.
func TestCostCounterGrowsWithItsKeys(t *testing.T) {
	values := make([]int, 1<<20)
	for i := range values {
		values[i] = i % 10
	}
	var sink map[int]int
	checkAllocsAtMost(t, "Counter of ten keys in 2^20 values", 8, func() { sink = Counter(values) })
	if len(sink) != 10 || sink[3] != len(values)/10+1 {
		t.Errorf("Counter counted %d keys, %d of them 3", len(sink), sink[3])
	}
}

// One key call per element; allocations no worse than a map and an append
// per distinct key.
func TestCostGroupBy(t *testing.T) {
	for _, n := range []int{100, 200} {
		calls := 0
		GroupBy(ascending(n), func(v int) int { calls++; return v % 3 })
		if calls != n {
			t.Errorf("n=%d: %d key calls", n, calls)
		}
	}
	key := func(v int) int { return v % 3 }
	at1000 := testing.AllocsPerRun(runs, func() { sinkMap = GroupBy(ascending(1000), key) })
	at2000 := testing.AllocsPerRun(runs, func() { sinkMap = GroupBy(ascending(2000), key) })
	// Three groups, each grown by append: doubling n adds about one reallocation per group.
	if at2000-at1000 > 6 {
		t.Errorf("GroupBy's allocations grew by %v when n doubled", at2000-at1000)
	}
}

func TestCostNthElementAllocatesNothing(t *testing.T) {
	input := medianOfThreeKiller(4096)
	scratch := make([]int, len(input))
	checkAllocs(t, "NthElement", 0, func() {
		copy(scratch, input)
		sinkInt = NthElement(scratch, len(scratch)/2)
	})
}

func TestCostMergeOneSliceOfExactSize(t *testing.T) {
	for _, n := range []int{100, 200} {
		a, b := ascending(n), ascending(n)
		checkAllocs(t, "Merge", 1, func() { sinkInts = Merge(a, b) })
		if got := Merge(a, b); cap(got) != 2*n {
			t.Errorf("n=%d: capacity %d", n, cap(got))
		}
	}
}

// The copy, and the kept prefix: the same at n and at 2n.
func TestCostSmallestLargest(t *testing.T) {
	for _, n := range []int{1000, 2000} {
		vs := ascending(n)
		checkAllocsAtMost(t, "Smallest", 2, func() { sinkInts = Smallest(vs, 10) })
		checkAllocsAtMost(t, "Largest", 2, func() { sinkInts = Largest(vs, 10) })
	}
}

func TestCostZipLongestOneSlice(t *testing.T) {
	a, b := ascending(100), ascending(200)
	checkAllocs(t, "ZipLongest", 1, func() { sinkPairs = ZipLongest(a, b, 0) })
	if got := ZipLongest(a, b, 0); len(got) != 200 {
		t.Errorf("len = %d", len(got))
	}
}
