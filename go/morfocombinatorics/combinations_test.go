package morfocombinatorics

import (
	"fmt"
	"slices"
	"testing"
)

// collect renders every selection a sequence yields as a string, so a
// whole enumeration compares as one slice.
func collect(seq func(func([]int) bool)) []string {
	var out []string
	for selection := range seq {
		out = append(out, fmt.Sprint(selection))
	}
	return out
}

func TestCombinations(t *testing.T) {
	tests := []struct {
		name string
		vs   []int
		r    int
		want []string
	}{
		{"pairs of three", []int{1, 2, 3}, 2, []string{"[1 2]", "[1 3]", "[2 3]"}},
		{"triples of four", []int{1, 2, 3, 4}, 3, []string{"[1 2 3]", "[1 2 4]", "[1 3 4]", "[2 3 4]"}},
		{"singles", []int{1, 2}, 1, []string{"[1]", "[2]"}},
		{"the whole input", []int{1, 2}, 2, []string{"[1 2]"}},
		{"r is zero", []int{1, 2}, 0, []string{"[]"}},
		{"r is zero on an empty input", []int{}, 0, []string{"[]"}},
		{"r greater than the length", []int{1}, 2, nil},
		{"empty input", []int{}, 1, nil},
		{"nil input", nil, 1, nil},
		{"unsorted input keeps its order", []int{3, 1, 2}, 2, []string{"[3 1]", "[3 2]", "[1 2]"}},
		{"duplicates select by position", []int{1, 1}, 1, []string{"[1]", "[1]"}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := collect(Combinations(tt.vs, tt.r)); !slices.Equal(got, tt.want) {
				t.Errorf("Combinations(%v, %d) = %v, want %v", tt.vs, tt.r, got, tt.want)
			}
		})
	}
}

func TestCombinationsYieldsFreshSlices(t *testing.T) {
	got := slices.Collect(Combinations([]int{1, 2, 3}, 2))
	want := [][]int{{1, 2}, {1, 3}, {2, 3}}
	if len(got) != len(want) {
		t.Fatalf("collected %d selections, want %d", len(got), len(want))
	}
	for i := range want {
		if !slices.Equal(got[i], want[i]) {
			t.Errorf("selection %d is %v, want %v — a reused buffer?", i, got[i], want[i])
		}
	}
}

func TestCombinationsStopsEarly(t *testing.T) {
	seen := 0
	for range Combinations([]int{1, 2, 3, 4}, 2) {
		seen++
		break
	}
	if seen != 1 {
		t.Errorf("a break took %d selections, want 1", seen)
	}
}

func TestCombinationsNegativeSizePanics(t *testing.T) {
	defer func() {
		if recover() == nil {
			t.Error("Combinations with a negative size did not panic")
		}
	}()
	Combinations([]int{1}, -1)
}

func TestCombinationsCounts(t *testing.T) {
	// C(5, r) for r = 0..5.
	want := []int{1, 5, 10, 10, 5, 1}
	vs := []int{1, 2, 3, 4, 5}
	for r, count := range want {
		if got := len(slices.Collect(Combinations(vs, r))); got != count {
			t.Errorf("Combinations(vs, %d) yielded %d, want %d", r, got, count)
		}
	}
}
