package morfocombinatorics

import (
	"slices"
	"testing"
)

func TestPermutations(t *testing.T) {
	tests := []struct {
		name string
		vs   []int
		r    int
		want []string
	}{
		{"every ordering of three", []int{1, 2, 3}, 3, []string{
			"[1 2 3]", "[1 3 2]", "[2 1 3]", "[2 3 1]", "[3 1 2]", "[3 2 1]",
		}},
		{"pairs of three", []int{1, 2, 3}, 2, []string{
			"[1 2]", "[1 3]", "[2 1]", "[2 3]", "[3 1]", "[3 2]",
		}},
		{"singles", []int{1, 2}, 1, []string{"[1]", "[2]"}},
		{"r is zero", []int{1, 2}, 0, []string{"[]"}},
		{"r is zero on an empty input", []int{}, 0, []string{"[]"}},
		{"r greater than the length", []int{1}, 2, nil},
		{"empty input", []int{}, 1, nil},
		{"nil input", nil, 1, nil},
		{"unsorted input keeps its order", []int{2, 1}, 2, []string{"[2 1]", "[1 2]"}},
		{"duplicates select by position", []int{1, 1}, 2, []string{"[1 1]", "[1 1]"}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := collect(Permutations(tt.vs, tt.r)); !slices.Equal(got, tt.want) {
				t.Errorf("Permutations(%v, %d) = %v, want %v", tt.vs, tt.r, got, tt.want)
			}
		})
	}
}

func TestPermutationsYieldsFreshSlices(t *testing.T) {
	got := slices.Collect(Permutations([]int{1, 2, 3}, 3))
	want := [][]int{{1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1}, {3, 1, 2}, {3, 2, 1}}
	if len(got) != len(want) {
		t.Fatalf("collected %d selections, want %d", len(got), len(want))
	}
	for i := range want {
		if !slices.Equal(got[i], want[i]) {
			t.Errorf("selection %d is %v, want %v — a reused buffer?", i, got[i], want[i])
		}
	}
}

func TestPermutationsStopsEarly(t *testing.T) {
	seen := 0
	for range Permutations([]int{1, 2, 3, 4}, 4) {
		seen++
		break
	}
	if seen != 1 {
		t.Errorf("a break took %d selections, want 1", seen)
	}
}

func TestPermutationsNegativeSizePanics(t *testing.T) {
	defer func() {
		if recover() == nil {
			t.Error("Permutations with a negative size did not panic")
		}
	}()
	Permutations([]int{1}, -1)
}

func TestPermutationsCounts(t *testing.T) {
	// 5!/(5-r)! for r = 0..5.
	want := []int{1, 5, 20, 60, 120, 120}
	vs := []int{1, 2, 3, 4, 5}
	for r, count := range want {
		if got := len(slices.Collect(Permutations(vs, r))); got != count {
			t.Errorf("Permutations(vs, %d) yielded %d, want %d", r, got, count)
		}
	}
}

func TestPermutationsLeavesTheInputAlone(t *testing.T) {
	vs := []int{1, 2, 3}
	for range Permutations(vs, 3) {
	}
	if !slices.Equal(vs, []int{1, 2, 3}) {
		t.Errorf("Permutations reordered its input: %v", vs)
	}
}
