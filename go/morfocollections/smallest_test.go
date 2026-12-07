package morfocollections

import (
	"math"
	"math/rand/v2"
	"slices"
	"testing"
)

func TestSmallestAndLargest(t *testing.T) {
	tests := []struct {
		name     string
		s        []int
		k        int
		smallest []int
		largest  []int
	}{
		{"site example", []int{7, 2, 9, 4, 1}, 3, []int{1, 2, 4}, []int{9, 7, 4}},
		{"one", []int{7, 2, 9, 4, 1}, 1, []int{1}, []int{9}},
		{"k of zero", []int{7, 2, 9}, 0, []int{}, []int{}},
		{"k of len gives every element sorted", []int{3, 1, 2}, 3, []int{1, 2, 3}, []int{3, 2, 1}},
		{"k past len gives every element sorted", []int{3, 1, 2}, 10, []int{1, 2, 3}, []int{3, 2, 1}},
		{"duplicates at the boundary", []int{5, 1, 5, 1, 5}, 2, []int{1, 1}, []int{5, 5}},
		{"all equal", []int{4, 4, 4, 4}, 2, []int{4, 4}, []int{4, 4}},
		{"one element", []int{8}, 1, []int{8}, []int{8}},
		{"empty", []int{}, 3, []int{}, []int{}},
		{"nil", nil, 0, []int{}, []int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			before := slices.Clone(tt.s)
			if got := Smallest(tt.s, tt.k); got == nil || !slices.Equal(got, tt.smallest) {
				t.Errorf("Smallest(%v, %d) = %#v, want %v", tt.s, tt.k, got, tt.smallest)
			}
			if got := Largest(tt.s, tt.k); got == nil || !slices.Equal(got, tt.largest) {
				t.Errorf("Largest(%v, %d) = %#v, want %v", tt.s, tt.k, got, tt.largest)
			}
			if !slices.Equal(tt.s, before) {
				t.Errorf("the input was modified: %v", tt.s)
			}
		})
	}
}

func TestSmallestAndLargestAgainstASortedCopy(t *testing.T) {
	r := rand.New(rand.NewPCG(21, 22))
	for range 3000 {
		n := r.IntN(200)
		s := randomInts(r, n)
		k := r.IntN(n + 3)
		sorted := slices.Sorted(slices.Values(s))
		desc := slices.Clone(sorted)
		slices.Reverse(desc)
		want := min(k, n)
		if got := Smallest(s, k); !slices.Equal(got, sorted[:want]) {
			t.Fatalf("Smallest(%v, %d) = %v, want %v", s, k, got, sorted[:want])
		}
		if got := Largest(s, k); !slices.Equal(got, desc[:want]) {
			t.Fatalf("Largest(%v, %d) = %v, want %v", s, k, got, desc[:want])
		}
	}
}

// The selection runs on a copy, and the result is a slice of its own.
func TestSmallestAndLargestDoNotAliasTheirInput(t *testing.T) {
	s := []int{3, 1, 2}
	for _, got := range [][]int{Smallest(s, 2), Largest(s, 2), Smallest(s, 5), Largest(s, 5)} {
		got[0] = 99
	}
	if !slices.Equal(s, []int{3, 1, 2}) {
		t.Errorf("writing a result changed the input: %v", s)
	}
}

// The ordering is cmp.Less: a NaN is the smallest of all.
func TestSmallestAndLargestOrderAsSlicesSort(t *testing.T) {
	nan := math.NaN()
	if got := Smallest([]float64{2, nan, 1}, 1); !math.IsNaN(got[0]) {
		t.Errorf("Smallest([2 NaN 1], 1) = %v, want [NaN]", got)
	}
	if got := Largest([]float64{2, nan, 1}, 2); !slices.Equal(got, []float64{2, 1}) {
		t.Errorf("Largest([2 NaN 1], 2) = %v, want [2 1]", got)
	}
	words := []string{"pear", "fig", "banana", "apple"}
	if got := Smallest(words, 2); !slices.Equal(got, []string{"apple", "banana"}) {
		t.Errorf("Smallest(words, 2) = %v", got)
	}
	if got := Largest(words, 2); !slices.Equal(got, []string{"pear", "fig"}) {
		t.Errorf("Largest(words, 2) = %v", got)
	}
}

func TestSmallestAndLargestPanicOnNegativeK(t *testing.T) {
	for name, f := range map[string]func([]int, int) []int{
		"Smallest": Smallest[[]int],
		"Largest":  Largest[[]int],
	} {
		t.Run(name, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Errorf("%s(s, -1) did not panic", name)
				}
			}()
			f([]int{1, 2, 3}, -1)
		})
	}
}
