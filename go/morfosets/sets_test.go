package morfosets

import (
	"maps"
	"slices"
	"testing"
)

func set(vs ...int) map[int]struct{} {
	s := make(map[int]struct{}, len(vs))
	for _, v := range vs {
		s[v] = struct{}{}
	}
	return s
}

func TestIsSubset(t *testing.T) {
	tests := []struct {
		name  string
		s     map[int]struct{}
		other map[int]struct{}
		want  bool
	}{
		{"proper subset", set(1, 2), set(1, 2, 3), true},
		{"equal sets", set(1, 2), set(1, 2), true},
		{"one element missing", set(1, 4), set(1, 2, 3), false},
		{"larger than other", set(1, 2, 3), set(1, 2), false},
		{"empty s", set(), set(1), true},
		{"empty other", set(1), set(), false},
		{"both empty", set(), set(), true},
		{"nil s", nil, set(1), true},
		{"nil other", set(1), nil, false},
		{"disjoint", set(1), set(2), false},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := IsSubset(tt.s, tt.other); got != tt.want {
				t.Errorf("IsSubset(%v, %v) = %v, want %v", tt.s, tt.other, got, tt.want)
			}
			// IsSuperset is the mirror, on every case.
			if got := IsSuperset(tt.other, tt.s); got != tt.want {
				t.Errorf("IsSuperset(%v, %v) = %v, want %v", tt.other, tt.s, got, tt.want)
			}
		})
	}
}

func TestIsSuperset(t *testing.T) {
	tests := []struct {
		name  string
		s     map[int]struct{}
		other map[int]struct{}
		want  bool
	}{
		{"proper superset", set(1, 2, 3), set(1, 2), true},
		{"equal sets", set(1, 2), set(1, 2), true},
		{"not a superset", set(1, 2), set(1, 2, 3), false},
		{"superset of empty", set(1), set(), true},
		{"empty s of non-empty", set(), set(1), false},
		{"both empty", set(), set(), true},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := IsSuperset(tt.s, tt.other); got != tt.want {
				t.Errorf("IsSuperset(%v, %v) = %v, want %v", tt.s, tt.other, got, tt.want)
			}
		})
	}
}

func TestIsDisjoint(t *testing.T) {
	tests := []struct {
		name  string
		s     map[int]struct{}
		other map[int]struct{}
		want  bool
	}{
		{"no shared element", set(1, 2), set(3, 4), true},
		{"one shared element", set(1, 2), set(2, 3), false},
		{"equal non-empty sets", set(1), set(1), false},
		{"smaller first", set(1), set(2, 3, 4), true},
		{"smaller second", set(2, 3, 4), set(1), true},
		{"empty s", set(), set(1), true},
		{"empty other", set(1), set(), true},
		{"both empty", set(), set(), true},
		{"nil s", nil, set(1), true},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := IsDisjoint(tt.s, tt.other); got != tt.want {
				t.Errorf("IsDisjoint(%v, %v) = %v, want %v", tt.s, tt.other, got, tt.want)
			}
			if got := IsDisjoint(tt.other, tt.s); got != tt.want {
				t.Errorf("IsDisjoint(%v, %v) = %v, want %v", tt.other, tt.s, got, tt.want)
			}
		})
	}
}

func TestSymmetricDifference(t *testing.T) {
	tests := []struct {
		name  string
		s     map[int]struct{}
		other map[int]struct{}
		want  []int
	}{
		{"overlapping", set(1, 2, 3), set(3, 4), []int{1, 2, 4}},
		{"disjoint", set(1), set(2), []int{1, 2}},
		{"equal", set(1, 2), set(1, 2), nil},
		{"empty s", set(), set(1, 2), []int{1, 2}},
		{"empty other", set(1, 2), set(), []int{1, 2}},
		{"both empty", set(), set(), nil},
		{"nil s", nil, set(1), []int{1}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			before, beforeOther := maps.Clone(tt.s), maps.Clone(tt.other)
			got := slices.Sorted(maps.Keys(SymmetricDifference(tt.s, tt.other)))
			if !slices.Equal(got, tt.want) {
				t.Errorf("SymmetricDifference(%v, %v) = %v, want %v", tt.s, tt.other, got, tt.want)
			}
			if !maps.Equal(tt.s, before) || !maps.Equal(tt.other, beforeOther) {
				t.Errorf("SymmetricDifference modified an input: %v, %v", tt.s, tt.other)
			}
		})
	}
}

func TestSymmetricDifferenceIsANewMap(t *testing.T) {
	s, other := set(1), set(2)
	result := SymmetricDifference(s, other)
	result[99] = struct{}{}
	if _, ok := s[99]; ok {
		t.Error("SymmetricDifference returned the first input rather than a new map")
	}
	if _, ok := other[99]; ok {
		t.Error("SymmetricDifference returned the second input rather than a new map")
	}
}
