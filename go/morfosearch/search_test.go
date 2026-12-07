package morfosearch

import "testing"

func TestSearch(t *testing.T) {
	tests := []struct {
		name string
		vs   []int
		sub  []int
		want int
	}{
		{"found at the front", []int{1, 2, 3}, []int{1, 2}, 0},
		{"found in the middle", []int{1, 2, 3, 4}, []int{2, 3}, 1},
		{"found at the end", []int{1, 2, 3}, []int{3}, 2},
		{"first of two occurrences", []int{1, 2, 1, 2}, []int{1, 2}, 0},
		{"absent", []int{1, 2, 3}, []int{2, 4}, -1},
		{"partial match then a mismatch", []int{1, 2, 1, 3}, []int{1, 3}, 2},
		{"empty sub", []int{1, 2}, []int{}, 0},
		{"empty sub in empty vs", []int{}, []int{}, 0},
		{"nil sub", []int{1, 2}, nil, 0},
		{"sub longer than vs", []int{1}, []int{1, 2}, -1},
		{"empty vs", []int{}, []int{1}, -1},
		{"nil vs", nil, []int{1}, -1},
		{"whole slice", []int{1, 2, 3}, []int{1, 2, 3}, 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := Search(tt.vs, tt.sub); got != tt.want {
				t.Errorf("Search(%v, %v) = %d, want %d", tt.vs, tt.sub, got, tt.want)
			}
		})
	}
}

func TestSearchStrings(t *testing.T) {
	vs := []string{"a", "b", "c"}
	if got := Search(vs, []string{"b", "c"}); got != 1 {
		t.Errorf("Search(%v, [b c]) = %d, want 1", vs, got)
	}
}
