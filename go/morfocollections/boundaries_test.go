package morfocollections

import (
	"fmt"
	"math"
	"math/rand/v2"
	"slices"
	"strings"
	"testing"
)

// Enormous and negative counts: the size arguments' own limits, none of
// which may reach an allocation, a wrapped index or an out-of-bounds read.

func TestEnormousCounts(t *testing.T) {
	vs := []int{3, 1, 2}
	for _, n := range []int{len(vs) + 1, math.MaxInt - 1, math.MaxInt} {
		yielded := 0
		for range Windows(vs, n) {
			yielded++
		}
		if yielded != 0 {
			t.Errorf("Windows(n=%d) yielded %d windows", n, yielded)
		}
	}
	for _, k := range []int{3, 4, math.MaxInt - 1, math.MaxInt} {
		equalSlice(t, fmt.Sprintf("Smallest(k=%d)", k), Smallest(vs, k), []int{1, 2, 3})
		equalSlice(t, fmt.Sprintf("Largest(k=%d)", k), Largest(vs, k), []int{3, 2, 1})
	}
	if got := Smallest(vs, 0); got == nil || len(got) != 0 {
		t.Errorf("Smallest(0) = %v", got)
	}
	if got := Largest(vs, 0); got == nil || len(got) != 0 {
		t.Errorf("Largest(0) = %v", got)
	}
}

func TestNegativeCountsPanic(t *testing.T) {
	vs := []int{3, 1, 2}
	for _, k := range []int{-1, -2, math.MinInt} {
		text := checkPanics(t, "Smallest", func() { Smallest(vs, k) })
		if !strings.Contains(text, fmt.Sprint(k)) {
			t.Errorf("Smallest's panic %q does not name %d", text, k)
		}
		text = checkPanics(t, "Largest", func() { Largest(vs, k) })
		if !strings.Contains(text, fmt.Sprint(k)) {
			t.Errorf("Largest's panic %q does not name %d", text, k)
		}
	}
	for _, k := range []int{-1, math.MinInt, 3, math.MaxInt} {
		text := checkPanics(t, "NthElement", func() { NthElement(vs, k) })
		if !strings.Contains(text, fmt.Sprint(k)) {
			t.Errorf("NthElement's panic %q does not name %d", text, k)
		}
	}
}

// The same answer as sorting, at the boundary values of the type.
func TestNthElementAtTheLimitsOfTheType(t *testing.T) {
	input := []int8{math.MaxInt8, math.MinInt8, 0, math.MaxInt8, math.MinInt8, -1, 1}
	sorted := slices.Sorted(slices.Values(input))
	for k := range input {
		if got := NthElement(slices.Clone(input), k); got != sorted[k] {
			t.Errorf("NthElement(%d) = %d, want %d", k, got, sorted[k])
		}
	}
}

// The classic killer of median-of-three quickselect: every split peels
// off almost nothing, so only the depth limit bounds the work. Built
// after Musser's introsort paper, separately from the code under test.
func medianOfThreeKiller(n int) []int {
	n += (4 - n%4) % 4 // the construction needs half of n to be even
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

// An adversarial input must still answer: the depth limit is there, the
// run is iterative, so neither the stack nor the walk blows up. Nothing
// here counts comparisons, cmp.Ordered leaving no way to hook one; the
// growth is in go/internal/local.
func TestNthElementAdversarialShapes(t *testing.T) {
	sizes := []int{1, 2, 3, 15, 16, 17, 18, 1000, 1 << 17}
	shapes := map[string]func(n int) []int{
		"median of three killer": medianOfThreeKiller,
		"all equal": func(n int) []int {
			return slices.Repeat([]int{7}, n)
		},
		"descending": func(n int) []int {
			s := make([]int, n)
			for i := range s {
				s[i] = n - i
			}
			return s
		},
		"organ pipe": func(n int) []int {
			s := make([]int, n)
			for i := range s {
				s[i] = min(i, n-i)
			}
			return s
		},
		"alternating extremes": func(n int) []int {
			s := make([]int, n)
			for i := range s {
				if i%2 == 0 {
					s[i] = math.MaxInt
				} else {
					s[i] = math.MinInt
				}
			}
			return s
		},
	}
	for name, shape := range shapes {
		t.Run(name, func(t *testing.T) {
			for _, n := range sizes {
				input := shape(n)
				sorted := slices.Sorted(slices.Values(input))
				for _, k := range []int{0, len(input) / 2, len(input) - 1} {
					s := slices.Clone(input)
					if got := NthElement(s, k); got != sorted[k] {
						t.Fatalf("n=%d k=%d: got %d, want %d", n, k, got, sorted[k])
					}
					if s[k] != sorted[k] {
						t.Fatalf("n=%d k=%d: s[k] = %d", n, k, s[k])
					}
					for _, v := range s[:k] {
						if v > sorted[k] {
							t.Fatalf("n=%d k=%d: %d before k", n, k, v)
						}
					}
					for _, v := range s[k+1:] {
						if v < sorted[k] {
							t.Fatalf("n=%d k=%d: %d after k", n, k, v)
						}
					}
					if !slices.Equal(slices.Sorted(slices.Values(s)), sorted) {
						t.Fatalf("n=%d k=%d: elements were lost", n, k)
					}
				}
			}
		})
	}
}

// Floats with the awkward values, at sizes past the sort cutoff, keep the
// slices.Sort order that the docs promise.
func TestNthElementFloatsWithNaNAndZeroes(t *testing.T) {
	const seed = 42
	r := rand.New(rand.NewPCG(seed, seed))
	pool := []float64{math.NaN(), math.Inf(-1), math.Inf(1), 0, math.Copysign(0, -1), 1, -1, math.MaxFloat64, math.SmallestNonzeroFloat64}
	for trial := range 300 {
		n := 1 + r.IntN(200)
		input := make([]float64, n)
		for i := range input {
			input[i] = pool[r.IntN(len(pool))]
		}
		k := r.IntN(n)
		sorted := slices.Clone(input)
		slices.Sort(sorted)
		got := NthElement(slices.Clone(input), k)
		if got != sorted[k] && !(math.IsNaN(got) && math.IsNaN(sorted[k])) {
			t.Fatalf("seed %d trial %d: NthElement(%v, %d) = %v, want %v", seed, trial, input, k, got, sorted[k])
		}
	}
}

// Smallest and Largest keep the same promise where NthElement's fallback
// and the k == len path meet.
func TestSmallestLargestAgainstASortAtEveryK(t *testing.T) {
	input := medianOfThreeKiller(64)
	sorted := slices.Sorted(slices.Values(input))
	for k := 0; k <= len(input)+1; k++ {
		take := min(k, len(input))
		equalSlice(t, fmt.Sprintf("Smallest(%d)", k), Smallest(input, k), sorted[:take])
		want := slices.Clone(sorted[len(sorted)-take:])
		slices.Reverse(want)
		equalSlice(t, fmt.Sprintf("Largest(%d)", k), Largest(input, k), want)
	}
}

// Merge at the two limits of the type, and with NaN on both sides.
func TestMergeAtTheLimits(t *testing.T) {
	got := Merge([]int64{math.MinInt64, 0}, []int64{math.MinInt64, math.MaxInt64})
	equalSlice(t, "Merge", got, []int64{math.MinInt64, math.MinInt64, 0, math.MaxInt64})

	mixed := Merge([]float64{math.NaN(), 1}, []float64{math.NaN(), 0, math.Inf(1)})
	if len(mixed) != 5 || !math.IsNaN(mixed[0]) || !math.IsNaN(mixed[1]) || mixed[2] != 0 || mixed[3] != 1 || !math.IsInf(mixed[4], 1) {
		t.Errorf("Merge with NaN = %v", mixed)
	}
}

// Unsorted inputs give an unspecified order, never a panic: every element
// of both still appears exactly once.
func TestMergeUnsortedKeepsTheMultiset(t *testing.T) {
	a, b := []int{9, 1, 5}, []int{4, 4, 0}
	got := Merge(a, b)
	if !slices.Equal(slices.Sorted(slices.Values(got)), []int{0, 1, 4, 4, 5, 9}) {
		t.Errorf("Merge(unsorted) = %v", got)
	}
}

// ChunkBy's and Windows' break paths: the work stops with the loop.
func TestLazyResultsStopWithTheLoop(t *testing.T) {
	const n = 100
	vs := make([]int, n)
	calls := 0
	for run := range ChunkBy(vs, func(a, b int) bool { calls++; return false }) {
		_ = run
		break
	}
	if calls != 1 {
		t.Errorf("ChunkBy ran %d comparisons before the break, want 1", calls)
	}
	seen := 0
	for range Windows(vs, 2) {
		seen++
		if seen == 3 {
			break
		}
	}
	if seen != 3 {
		t.Errorf("Windows yielded %d after the break", seen)
	}
	// Building the sequence does nothing until it is ranged.
	calls = 0
	_ = ChunkBy(vs, func(a, b int) bool { calls++; return true })
	if calls != 0 {
		t.Errorf("ChunkBy called its predicate %d times before being ranged", calls)
	}
}

func TestLazySequencesCanBeWalkedTwice(t *testing.T) {
	vs := []int{1, 1, 2}
	same := func(a, b int) bool { return a == b }
	seq := ChunkBy(vs, same)
	if first, second := collectRuns[[]int](seq), collectRuns[[]int](seq); fmt.Sprint(first) != fmt.Sprint(second) {
		t.Errorf("ChunkBy changed between walks: %v, %v", first, second)
	}
	windows := Windows(vs, 2)
	if first, second := collectRuns[[]int](windows), collectRuns[[]int](windows); fmt.Sprint(first) != fmt.Sprint(second) {
		t.Errorf("Windows changed between walks: %v, %v", first, second)
	}
}

// A panic raised by a predicate is the caller's and comes straight out.
func TestPredicatePanicsAreNotSwallowed(t *testing.T) {
	boom := func(int) bool { panic("boom") }
	for name, call := range map[string]func(){
		"CountFunc": func() { CountFunc([]int{1}, boom) },
		"Partition": func() { Partition([]int{1}, boom) },
		"TakeWhile": func() { TakeWhile([]int{1}, boom) },
		"DropWhile": func() { DropWhile([]int{1}, boom) },
	} {
		if text := checkPanics(t, name, call); !strings.Contains(text, "boom") {
			t.Errorf("%s panicked with %q", name, text)
		}
	}
}
