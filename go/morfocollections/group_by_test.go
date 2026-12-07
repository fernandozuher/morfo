package morfocollections

import (
	"maps"
	"slices"
	"testing"
)

func TestGroupBy(t *testing.T) {
	parity := func(v int) int { return v % 2 }
	tests := []struct {
		name string
		s    []int
		want map[int][]int
	}{
		{"site example", []int{3, 1, 4, 1, 5, 9, 2, 6}, map[int][]int{1: {3, 1, 1, 5, 9}, 0: {4, 2, 6}}},
		{"order within a group is the input's", []int{6, 4, 2}, map[int][]int{0: {6, 4, 2}}},
		{"one group", []int{1, 3}, map[int][]int{1: {1, 3}}},
		{"empty", []int{}, map[int][]int{}},
		{"nil", nil, map[int][]int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			before := slices.Clone(tt.s)
			got := GroupBy(tt.s, parity)
			if got == nil {
				t.Fatalf("GroupBy(%v) returned a nil map", tt.s)
			}
			if !maps.EqualFunc(got, tt.want, slices.Equal) {
				t.Errorf("GroupBy(%v) = %v, want %v", tt.s, got, tt.want)
			}
			if !slices.Equal(tt.s, before) {
				t.Errorf("GroupBy modified its input: %v", tt.s)
			}
		})
	}
}

func TestGroupByCallsTheKeyOncePerElement(t *testing.T) {
	calls := 0
	s := []string{"apple", "avocado", "banana", "cherry", "blueberry"}
	got := GroupBy(s, func(w string) byte {
		calls++
		return w[0]
	})
	if calls != len(s) {
		t.Errorf("the key was called %d times, want %d", calls, len(s))
	}
	if !slices.Equal(got['b'], []string{"banana", "blueberry"}) {
		t.Errorf("GroupBy by first letter put %v under 'b'", got['b'])
	}
}
