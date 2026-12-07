package morfocollections

import (
	"math/rand/v2"
	"slices"
	"testing"
)

func TestZipLongest(t *testing.T) {
	tests := []struct {
		name string
		a, b []int
		fill int
		want [][2]int
	}{
		{"site example, a longer", []int{1, 2, 3}, []int{4, 5}, 0, [][2]int{{1, 4}, {2, 5}, {3, 0}}},
		{"b longer", []int{1}, []int{4, 5, 6}, -1, [][2]int{{1, 4}, {-1, 5}, {-1, 6}}},
		{"equal lengths, no fill", []int{1, 2}, []int{3, 4}, 9, [][2]int{{1, 3}, {2, 4}}},
		{"a empty", []int{}, []int{7, 8}, 0, [][2]int{{0, 7}, {0, 8}}},
		{"b empty", []int{7, 8}, nil, 0, [][2]int{{7, 0}, {8, 0}}},
		{"both empty", []int{}, []int{}, 0, [][2]int{}},
		{"both nil", nil, nil, 0, [][2]int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			beforeA, beforeB := slices.Clone(tt.a), slices.Clone(tt.b)
			got := ZipLongest(tt.a, tt.b, tt.fill)
			if got == nil || !slices.Equal(got, tt.want) {
				t.Errorf("ZipLongest(%v, %v, %d) = %#v, want %v", tt.a, tt.b, tt.fill, got, tt.want)
			}
			if !slices.Equal(tt.a, beforeA) || !slices.Equal(tt.b, beforeB) {
				t.Errorf("ZipLongest modified an input: %v, %v", tt.a, tt.b)
			}
		})
	}
}

func TestZipLongestLengthAndContents(t *testing.T) {
	r := rand.New(rand.NewPCG(41, 42))
	for range 2000 {
		a, b := randomInts(r, r.IntN(15)), randomInts(r, r.IntN(15))
		const fill = 1000
		got := ZipLongest(a, b, fill)
		if len(got) != max(len(a), len(b)) {
			t.Fatalf("ZipLongest(%v, %v) has %d pairs, want %d", a, b, len(got), max(len(a), len(b)))
		}
		for i, p := range got {
			wantA, wantB := fill, fill
			if i < len(a) {
				wantA = a[i]
			}
			if i < len(b) {
				wantB = b[i]
			}
			if p != [2]int{wantA, wantB} {
				t.Fatalf("ZipLongest(%v, %v)[%d] = %v, want [%d %d]", a, b, i, p, wantA, wantB)
			}
		}
	}
}

func TestZipLongestStrings(t *testing.T) {
	got := ZipLongest([]string{"a"}, []string{"x", "y"}, "-")
	if !slices.Equal(got, [][2]string{{"a", "x"}, {"-", "y"}}) {
		t.Errorf("ZipLongest(strings) = %q", got)
	}
}
