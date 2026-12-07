package morfocollections

import (
	"math"
	"slices"
	"testing"
)

func TestDistinct(t *testing.T) {
	tests := []struct {
		name string
		s    []int
		want []int
	}{
		{"spec example", []int{1, 2, 1, 1, 3}, []int{1, 2, 3}},
		{"site example", []int{3, 1, 3, 2, 1}, []int{3, 1, 2}},
		{"first occurrence is kept, not sorted", []int{5, 1, 5, 0}, []int{5, 1, 0}},
		{"no duplicates", []int{1, 2, 3}, []int{1, 2, 3}},
		{"all equal", []int{4, 4, 4}, []int{4}},
		{"duplicates far apart, not only neighbours", []int{1, 2, 3, 1}, []int{1, 2, 3}},
		{"one element", []int{9}, []int{9}},
		{"empty", []int{}, []int{}},
		{"nil", nil, []int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			before := slices.Clone(tt.s)
			got := Distinct(tt.s)
			if !slices.Equal(got, tt.want) {
				t.Errorf("Distinct(%v) = %v, want %v", tt.s, got, tt.want)
			}
			if !slices.Equal(tt.s, before) {
				t.Errorf("Distinct modified its input: %v", tt.s)
			}
		})
	}
}

func TestDistinctDoesNotAliasItsInput(t *testing.T) {
	s := []int{1, 2, 3}
	got := Distinct(s)
	got[0] = 99
	if s[0] != 1 {
		t.Errorf("writing the result changed the input: %v", s)
	}
}

func TestDistinctKeepsEveryNaN(t *testing.T) {
	nan := math.NaN()
	got := Distinct([]float64{nan, 1, nan, 1})
	if len(got) != 3 || !math.IsNaN(got[0]) || got[1] != 1 || !math.IsNaN(got[2]) {
		t.Errorf("Distinct([NaN 1 NaN 1]) = %v, want [NaN 1 NaN]", got)
	}
}

func TestDistinctStringsAndDefinedType(t *testing.T) {
	type words []string
	got := Distinct(words{"b", "a", "b", "c", "a"})
	if !slices.Equal(got, words{"b", "a", "c"}) {
		t.Errorf("Distinct(words) = %v", got)
	}
}
