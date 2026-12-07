package morfocombinatorics

import (
	"slices"
	"testing"
)

func TestNextPermutation(t *testing.T) {
	tests := []struct {
		name string
		vs   []int
		want []int
		ok   bool
	}{
		{"first step", []int{1, 2, 3}, []int{1, 3, 2}, true},
		{"carry into the middle", []int{1, 3, 2}, []int{2, 1, 3}, true},
		{"last step", []int{3, 1, 2}, []int{3, 2, 1}, true},
		{"descending wraps to ascending", []int{3, 2, 1}, []int{1, 2, 3}, false},
		{"duplicates", []int{1, 1, 2}, []int{1, 2, 1}, true},
		{"duplicates at the end", []int{2, 1, 1}, []int{1, 1, 2}, false},
		{"two elements", []int{1, 2}, []int{2, 1}, true},
		{"single element", []int{1}, []int{1}, false},
		{"empty", []int{}, []int{}, false},
		{"nil", nil, nil, false},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			vs := slices.Clone(tt.vs)
			got := NextPermutation(vs)
			if got != tt.ok {
				t.Errorf("NextPermutation(%v) = %v, want %v", tt.vs, got, tt.ok)
			}
			if !slices.Equal(vs, tt.want) {
				t.Errorf("NextPermutation(%v) left %v, want %v", tt.vs, vs, tt.want)
			}
		})
	}
}

func TestPrevPermutation(t *testing.T) {
	tests := []struct {
		name string
		vs   []int
		want []int
		ok   bool
	}{
		{"first step back", []int{3, 2, 1}, []int{3, 1, 2}, true},
		{"borrow from the middle", []int{2, 1, 3}, []int{1, 3, 2}, true},
		{"last step back", []int{1, 3, 2}, []int{1, 2, 3}, true},
		{"ascending wraps to descending", []int{1, 2, 3}, []int{3, 2, 1}, false},
		{"duplicates", []int{1, 2, 1}, []int{1, 1, 2}, true},
		{"two elements", []int{2, 1}, []int{1, 2}, true},
		{"single element", []int{1}, []int{1}, false},
		{"empty", []int{}, []int{}, false},
		{"nil", nil, nil, false},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			vs := slices.Clone(tt.vs)
			got := PrevPermutation(vs)
			if got != tt.ok {
				t.Errorf("PrevPermutation(%v) = %v, want %v", tt.vs, got, tt.ok)
			}
			if !slices.Equal(vs, tt.want) {
				t.Errorf("PrevPermutation(%v) left %v, want %v", tt.vs, vs, tt.want)
			}
		})
	}
}

// The do-while loop the false result is designed for walks every
// arrangement once and comes back where it started.
func TestNextPermutationWalksEveryArrangement(t *testing.T) {
	vs := []int{1, 2, 3, 4}
	var seen []string
	for ok := true; ok; ok = NextPermutation(vs) {
		seen = append(seen, string(rune('0'+vs[0]))+string(rune('0'+vs[1]))+
			string(rune('0'+vs[2]))+string(rune('0'+vs[3])))
	}
	if len(seen) != 24 {
		t.Errorf("walked %d arrangements, want 24", len(seen))
	}
	if !slices.IsSorted(seen) {
		t.Error("the walk was not in lexicographic order")
	}
	if !slices.Equal(vs, []int{1, 2, 3, 4}) {
		t.Errorf("the walk ended on %v, want the ascending order it started from", vs)
	}
}

func TestPrevPermutationUndoesNext(t *testing.T) {
	vs := []int{1, 3, 2, 4}
	before := slices.Clone(vs)
	if !NextPermutation(vs) {
		t.Fatal("NextPermutation reported no next arrangement")
	}
	if !PrevPermutation(vs) {
		t.Fatal("PrevPermutation reported no previous arrangement")
	}
	if !slices.Equal(vs, before) {
		t.Errorf("next then prev left %v, want %v", vs, before)
	}
}

func TestNextPermutationStrings(t *testing.T) {
	vs := []string{"a", "b", "c"}
	if !NextPermutation(vs) || !slices.Equal(vs, []string{"a", "c", "b"}) {
		t.Errorf("NextPermutation on strings left %v", vs)
	}
}
