package morfosearch

import "testing"

func TestMismatch(t *testing.T) {
	tests := []struct {
		name string
		a    []int
		b    []int
		want int
	}{
		{"differ at once", []int{1, 2}, []int{9, 2}, 0},
		{"differ in the middle", []int{1, 2, 3}, []int{1, 9, 3}, 1},
		{"equal", []int{1, 2, 3}, []int{1, 2, 3}, 3},
		{"a is a prefix of b", []int{1, 2}, []int{1, 2, 3}, 2},
		{"b is a prefix of a", []int{1, 2, 3}, []int{1, 2}, 2},
		{"a empty", []int{}, []int{1}, 0},
		{"b empty", []int{1}, []int{}, 0},
		{"both empty", []int{}, []int{}, 0},
		{"both nil", nil, nil, 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := Mismatch(tt.a, tt.b); got != tt.want {
				t.Errorf("Mismatch(%v, %v) = %d, want %d", tt.a, tt.b, got, tt.want)
			}
			if got := Mismatch(tt.a, tt.b); got < 0 {
				t.Errorf("Mismatch(%v, %v) = %d, must never be negative", tt.a, tt.b, got)
			}
		})
	}
}
