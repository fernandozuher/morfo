package morfocollections

import (
	"math"
	"math/rand/v2"
	"slices"
	"testing"
)

func TestMerge(t *testing.T) {
	tests := []struct {
		name string
		a, b []int
		want []int
	}{
		{"site example", []int{1, 4, 6}, []int{2, 3, 5}, []int{1, 2, 3, 4, 5, 6}},
		{"a entirely first", []int{1, 2}, []int{3, 4}, []int{1, 2, 3, 4}},
		{"b entirely first", []int{3, 4}, []int{1, 2}, []int{1, 2, 3, 4}},
		{"different lengths", []int{5}, []int{1, 2, 3, 9}, []int{1, 2, 3, 5, 9}},
		{"duplicates across and within", []int{1, 2, 2}, []int{2, 3}, []int{1, 2, 2, 2, 3}},
		{"negatives", []int{-5, 0}, []int{-3, 7}, []int{-5, -3, 0, 7}},
		{"a empty", []int{}, []int{1, 2}, []int{1, 2}},
		{"b empty", []int{1, 2}, []int{}, []int{1, 2}},
		{"both empty", []int{}, []int{}, []int{}},
		{"both nil", nil, nil, []int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			beforeA, beforeB := slices.Clone(tt.a), slices.Clone(tt.b)
			got := Merge(tt.a, tt.b)
			if got == nil || !slices.Equal(got, tt.want) {
				t.Errorf("Merge(%v, %v) = %#v, want %v", tt.a, tt.b, got, tt.want)
			}
			if !slices.Equal(tt.a, beforeA) || !slices.Equal(tt.b, beforeB) {
				t.Errorf("Merge modified an input: %v, %v", tt.a, tt.b)
			}
		})
	}
}

// Ties are stable: of two equal elements the one from a comes first.
// -0.0 and +0.0 are equal under cmp.Less but tell apart by their sign.
func TestMergeTiesTakeAFirst(t *testing.T) {
	neg, pos := math.Copysign(0, -1), 0.0
	got := Merge([]float64{neg}, []float64{pos})
	if !math.Signbit(got[0]) || math.Signbit(got[1]) {
		t.Errorf("Merge([-0], [+0]) = %v with signs %v %v, want -0 first", got, math.Signbit(got[0]), math.Signbit(got[1]))
	}
	got = Merge([]float64{pos}, []float64{neg})
	if math.Signbit(got[0]) || !math.Signbit(got[1]) {
		t.Errorf("Merge([+0], [-0]) = %v with signs %v %v, want +0 first", got, math.Signbit(got[0]), math.Signbit(got[1]))
	}
	got = Merge([]float64{neg, neg}, []float64{pos, pos, 1})
	for i, wantNeg := range []bool{true, true, false, false} {
		if math.Signbit(got[i]) != wantNeg {
			t.Fatalf("Merge([-0 -0], [+0 +0 1]): element %d has the wrong sign: %v", i, got)
		}
	}
}

// The ordering is cmp.Less, so a NaN is the smallest and inputs sorted
// by slices.Sort merge to what slices.Sort gives.
func TestMergeOrdersAsSlicesSort(t *testing.T) {
	nan := math.NaN()
	got := Merge([]float64{nan, 2}, []float64{1, 3})
	if len(got) != 4 || !math.IsNaN(got[0]) || got[1] != 1 || got[2] != 2 || got[3] != 3 {
		t.Errorf("Merge([NaN 2], [1 3]) = %v, want [NaN 1 2 3]", got)
	}
	words := Merge([]string{"apple", "pear"}, []string{"banana", "fig"})
	if !slices.Equal(words, []string{"apple", "banana", "fig", "pear"}) {
		t.Errorf("Merge(words) = %v", words)
	}
}

// Unsorted input gives an unspecified order but never a panic, and every
// element of both still appears once.
func TestMergeUnsortedInputKeepsEveryElement(t *testing.T) {
	r := rand.New(rand.NewPCG(11, 12))
	for range 500 {
		a, b := randomInts(r, r.IntN(20)), randomInts(r, r.IntN(20))
		got := Merge(a, b)
		want := slices.Sorted(slices.Values(slices.Concat(a, b)))
		if !slices.Equal(slices.Sorted(slices.Values(got)), want) {
			t.Fatalf("Merge(%v, %v) = %v is not a permutation of both", a, b, got)
		}
	}
}

func TestMergeAgainstConcatAndSort(t *testing.T) {
	r := rand.New(rand.NewPCG(13, 14))
	for range 3000 {
		a := slices.Sorted(slices.Values(randomInts(r, r.IntN(40))))
		b := slices.Sorted(slices.Values(randomInts(r, r.IntN(40))))
		want := slices.Sorted(slices.Values(slices.Concat(a, b)))
		if got := Merge(a, b); !slices.Equal(got, want) {
			t.Fatalf("Merge(%v, %v) = %v, want %v", a, b, got, want)
		}
	}
}

func TestMergeDefinedTypeAndNoAlias(t *testing.T) {
	type scores []int
	a, b := scores{1, 3}, scores{2}
	got := Merge(a, b)
	if !slices.Equal(got, scores{1, 2, 3}) {
		t.Errorf("Merge(scores) = %v", got)
	}
	got[0] = 99
	if a[0] != 1 {
		t.Errorf("writing the result changed the input: %v", a)
	}
}

// randomInts draws n ints from a small range, so duplicates are common.
func randomInts(r *rand.Rand, n int) []int {
	s := make([]int, n)
	for i := range s {
		s[i] = r.IntN(2*n+1) - n
	}
	return s
}
