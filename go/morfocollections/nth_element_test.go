package morfocollections

import (
	"math"
	"math/rand/v2"
	"slices"
	"testing"
)

// checkNth asserts what NthElement promises: s[k] is the sorted slice's
// k-th element, the elements are a permutation of the input, nothing
// before k is greater and nothing after it is smaller.
func checkNth(t *testing.T, input []int, k int) {
	t.Helper()
	s := slices.Clone(input)
	sorted := slices.Sorted(slices.Values(input))
	got := NthElement(s, k)
	if got != sorted[k] {
		t.Fatalf("NthElement(%v, %d) = %d, want %d", input, k, got, sorted[k])
	}
	if s[k] != got {
		t.Fatalf("NthElement(%v, %d) returned %d but left %d at k", input, k, got, s[k])
	}
	for i := range k {
		if s[i] > got {
			t.Fatalf("NthElement(%v, %d): s[%d] = %d is greater than s[k] = %d", input, k, i, s[i], got)
		}
	}
	for i := k + 1; i < len(s); i++ {
		if s[i] < got {
			t.Fatalf("NthElement(%v, %d): s[%d] = %d is smaller than s[k] = %d", input, k, i, s[i], got)
		}
	}
	if !slices.Equal(slices.Sorted(slices.Values(s)), sorted) {
		t.Fatalf("NthElement(%v, %d) is not a permutation of its input: %v", input, k, s)
	}
}

func TestNthElement(t *testing.T) {
	tests := []struct {
		name string
		s    []int
		k    int
		want int
	}{
		{"site example", []int{7, 2, 9, 4, 1}, 2, 4},
		{"the smallest", []int{7, 2, 9, 4, 1}, 0, 1},
		{"the largest", []int{7, 2, 9, 4, 1}, 4, 9},
		{"the median", []int{5, 3, 8, 1, 9, 2, 7}, 3, 5},
		{"one element", []int{42}, 0, 42},
		{"duplicates", []int{3, 1, 3, 3, 2}, 3, 3},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			s := slices.Clone(tt.s)
			if got := NthElement(s, tt.k); got != tt.want {
				t.Errorf("NthElement(%v, %d) = %d, want %d", tt.s, tt.k, got, tt.want)
			}
			checkNth(t, tt.s, tt.k)
		})
	}
}

func TestNthElementAgainstASortedCopy(t *testing.T) {
	r := rand.New(rand.NewPCG(5, 6))
	for range 3000 {
		n := 1 + r.IntN(300)
		spread := 1 + r.IntN(2*n) // small spreads give many duplicates
		s := make([]int, n)
		for i := range s {
			s[i] = r.IntN(spread) - spread/2
		}
		checkNth(t, s, r.IntN(n))
	}
}

func TestNthElementShapes(t *testing.T) {
	const n = 2000
	shapes := map[string]func(i int) int{
		"sorted":       func(i int) int { return i },
		"reversed":     func(i int) int { return n - i },
		"all equal":    func(int) int { return 7 },
		"two values":   func(i int) int { return i % 2 },
		"organ pipe":   func(i int) int { return min(i, n-i) },
		"sawtooth":     func(i int) int { return i % 37 },
		"few distinct": func(i int) int { return (i * 7919) % 5 },
	}
	for name, f := range shapes {
		t.Run(name, func(t *testing.T) {
			s := make([]int, n)
			for i := range s {
				s[i] = f(i)
			}
			for _, k := range []int{0, 1, n / 3, n / 2, n - 2, n - 1} {
				checkNth(t, s, k)
			}
		})
	}
}

// TestNthElementDepthFallback runs the select with its depth budget cut
// to nothing and to a few levels, so the slices.Sort fallback is what
// answers — the path a pathological input takes on a full budget.
func TestNthElementDepthFallback(t *testing.T) {
	r := rand.New(rand.NewPCG(7, 8))
	for _, depth := range []int{0, 1, 2, 3} {
		for range 500 {
			n := 1 + r.IntN(400)
			input := make([]int, n)
			for i := range input {
				input[i] = r.IntN(n)
			}
			k := r.IntN(n)
			s := slices.Clone(input)
			want := slices.Sorted(slices.Values(input))[k]
			if got := nthElement(s, k, depth); got != want {
				t.Fatalf("nthElement(%v, %d, depth %d) = %d, want %d", input, k, depth, got, want)
			}
			for i := range k {
				if s[i] > want {
					t.Fatalf("depth %d: s[%d] = %d before k is greater than %d", depth, i, s[i], want)
				}
			}
			for i := k + 1; i < n; i++ {
				if s[i] < want {
					t.Fatalf("depth %d: s[%d] = %d after k is smaller than %d", depth, i, s[i], want)
				}
			}
		}
	}
}

func TestNthElementStringsAndFloats(t *testing.T) {
	words := []string{"pear", "fig", "banana", "apple"}
	if got := NthElement(words, 1); got != "banana" {
		t.Errorf("NthElement(words, 1) = %q, want banana", got)
	}
	nan := math.NaN()
	fs := []float64{3, nan, 1, 2}
	if got := NthElement(fs, 0); !math.IsNaN(got) {
		t.Errorf("NthElement(%v, 0) = %v, want NaN — placed first, as slices.Sort places it", fs, got)
	}
	if got := NthElement([]float64{3, nan, 1, 2}, 2); got != 2 {
		t.Errorf("NthElement([3 NaN 1 2], 2) = %v, want 2", got)
	}
}

func TestNthElementPanicsOutOfRange(t *testing.T) {
	tests := []struct {
		name string
		s    []int
		k    int
	}{
		{"negative", []int{1, 2, 3}, -1},
		{"len", []int{1, 2, 3}, 3},
		{"past len", []int{1, 2, 3}, 10},
		{"empty", []int{}, 0},
		{"nil", nil, 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Errorf("NthElement(%v, %d) did not panic", tt.s, tt.k)
				}
			}()
			NthElement(tt.s, tt.k)
		})
	}
}
