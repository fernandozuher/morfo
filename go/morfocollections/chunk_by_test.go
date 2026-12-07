package morfocollections

import (
	"fmt"
	"math/rand/v2"
	"slices"
	"testing"
)

func sameParity(a, b int) bool { return a%2 == b%2 }

func TestChunkBy(t *testing.T) {
	equal := func(a, b int) bool { return a == b }
	ascending := func(a, b int) bool { return a <= b }
	tests := []struct {
		name string
		s    []int
		same func(a, b int) bool
		want []string
	}{
		{"spec example, equality", []int{1, 1, 2, 3, 3}, equal, []string{"[1 1]", "[2]", "[3 3]"}},
		{"site example, parity as a key", []int{3, 1, 4, 1, 5, 9, 2, 6}, sameParity, []string{"[3 1]", "[4]", "[1 5 9]", "[2 6]"}},
		{"ascending runs, a binary predicate no key spells", []int{1, 2, 2, 1, 3, 0}, ascending, []string{"[1 2 2]", "[1 3]", "[0]"}},
		{"one run", []int{2, 4, 6}, sameParity, []string{"[2 4 6]"}},
		{"every element its own run", []int{1, 2, 3}, equal, []string{"[1]", "[2]", "[3]"}},
		{"one element", []int{7}, equal, []string{"[7]"}},
		{"empty", []int{}, equal, nil},
		{"nil", nil, equal, nil},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			before := slices.Clone(tt.s)
			var got []string
			for run := range ChunkBy(tt.s, tt.same) {
				got = append(got, fmt.Sprint(run))
			}
			if !slices.Equal(got, tt.want) {
				t.Errorf("ChunkBy(%v) = %v, want %v", tt.s, got, tt.want)
			}
			if !slices.Equal(tt.s, before) {
				t.Errorf("ChunkBy modified its input: %v", tt.s)
			}
		})
	}
}

// same is called once per neighbouring pair: len(s)-1 times.
func TestChunkByCallsThePredicateOncePerPair(t *testing.T) {
	for n := range 8 {
		s := make([]int, n)
		for i := range s {
			s[i] = i / 2
		}
		calls := 0
		same := func(a, b int) bool { calls++; return a == b }
		for range ChunkBy(s, same) {
		}
		if want := max(n-1, 0); calls != want {
			t.Errorf("ChunkBy over %d elements called same %d times, want %d", n, calls, want)
		}
	}
}

func TestChunkByStopsWhenTheLoopBreaks(t *testing.T) {
	calls := 0
	same := func(a, b int) bool { calls++; return a == b }
	for run := range ChunkBy([]int{1, 1, 2, 3, 3}, same) {
		if !slices.Equal(run, []int{1, 1}) {
			t.Errorf("first run = %v, want [1 1]", run)
		}
		break
	}
	if calls != 2 {
		t.Errorf("breaking after the first run made %d calls, want 2", calls)
	}
}

// Runs are subslices of the input with their capacity clipped, as
// slices.Chunk yields them.
func TestChunkByRunsAliasTheInputAndAreClipped(t *testing.T) {
	s := []int{1, 1, 2}
	runs := slices.Collect(ChunkBy(s, func(a, b int) bool { return a == b }))
	runs[0][0] = 9
	if s[0] != 9 {
		t.Errorf("a write through a run left the input as %v; runs must alias it", s)
	}
	if cap(runs[0]) != len(runs[0]) {
		t.Errorf("run %v has capacity %d, want it clipped to %d", runs[0], cap(runs[0]), len(runs[0]))
	}
	_ = append(runs[0], 7)
	if s[2] != 2 {
		t.Errorf("appending to a run overwrote the next one: %v", s)
	}
}

func TestChunkByAgainstALoop(t *testing.T) {
	r := rand.New(rand.NewPCG(31, 32))
	for range 2000 {
		s := randomInts(r, r.IntN(30))
		var want [][]int
		for i, v := range s {
			if i == 0 || !sameParity(s[i-1], v) {
				want = append(want, nil)
			}
			want[len(want)-1] = append(want[len(want)-1], v)
		}
		got := slices.Collect(ChunkBy(s, sameParity))
		if len(got) != len(want) {
			t.Fatalf("ChunkBy(%v) = %v, want %v", s, got, want)
		}
		for i := range got {
			if !slices.Equal(got[i], want[i]) {
				t.Fatalf("ChunkBy(%v) = %v, want %v", s, got, want)
			}
		}
		if !slices.Equal(slices.Concat(got...), s) {
			t.Fatalf("the runs of %v do not join back into it: %v", s, got)
		}
	}
}

func TestChunkByStringsAndDefinedType(t *testing.T) {
	type words []string
	sameInitial := func(a, b string) bool { return a[0] == b[0] }
	got := slices.Collect(ChunkBy(words{"ant", "ape", "bee", "cat", "cow"}, sameInitial))
	if fmt.Sprint(got) != "[[ant ape] [bee] [cat cow]]" {
		t.Errorf("ChunkBy(words) = %v", got)
	}
}
