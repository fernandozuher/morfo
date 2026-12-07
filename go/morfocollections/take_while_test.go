package morfocollections

import (
	"slices"
	"testing"
)

func TestTakeWhile(t *testing.T) {
	positive := func(v int) bool { return v > 0 }
	tests := []struct {
		name string
		vs   []int
		pred func(int) bool
		want []int
	}{
		{"a leading run", []int{1, 2, -1, 3}, positive, []int{1, 2}},
		{"nothing satisfies", []int{-1, 1}, positive, []int{}},
		{"everything satisfies", []int{1, 2}, positive, []int{1, 2}},
		{"only the leading run, not a later one", []int{1, -1, 2}, positive, []int{1}},
		{"empty", []int{}, positive, []int{}},
		{"nil", nil, positive, nil},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := TakeWhile(tt.vs, tt.pred); !slices.Equal(got, tt.want) {
				t.Errorf("TakeWhile(%v) = %v, want %v", tt.vs, got, tt.want)
			}
		})
	}
}

func TestDropWhile(t *testing.T) {
	positive := func(v int) bool { return v > 0 }
	tests := []struct {
		name string
		vs   []int
		pred func(int) bool
		want []int
	}{
		{"a leading run", []int{1, 2, -1, 3}, positive, []int{-1, 3}},
		{"nothing satisfies", []int{-1, 1}, positive, []int{-1, 1}},
		{"everything satisfies", []int{1, 2}, positive, []int{}},
		{"only the leading run, not a later one", []int{1, -1, 2}, positive, []int{-1, 2}},
		{"empty", []int{}, positive, []int{}},
		{"nil", nil, positive, []int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := DropWhile(tt.vs, tt.pred); !slices.Equal(got, tt.want) {
				t.Errorf("DropWhile(%v) = %v, want %v", tt.vs, got, tt.want)
			}
		})
	}
}

// The doc comment promises the two cover the input between them.
func TestTakeWhileAndDropWhileCoverTheInput(t *testing.T) {
	pred := func(v int) bool { return v < 3 }
	for _, vs := range [][]int{{}, {1}, {5}, {1, 2, 3, 4}, {3, 1, 2}, {1, 2}} {
		joined := slices.Concat(TakeWhile(vs, pred), DropWhile(vs, pred))
		if !slices.Equal(joined, vs) {
			t.Errorf("TakeWhile ++ DropWhile of %v is %v", vs, joined)
		}
	}
}

func TestTakeWhileCallsThePredicateThroughTheFirstFailure(t *testing.T) {
	calls := 0
	TakeWhile([]int{1, 2, -1, 3, 4}, func(v int) bool {
		calls++
		return v > 0
	})
	if calls != 3 {
		t.Errorf("the predicate was called %d times, want 3", calls)
	}
}

func TestDropWhileCallsThePredicateThroughTheFirstFailure(t *testing.T) {
	calls := 0
	DropWhile([]int{1, 2, -1, 3, 4}, func(v int) bool {
		calls++
		return v > 0
	})
	if calls != 3 {
		t.Errorf("the predicate was called %d times, want 3", calls)
	}
}

// Both hand back subslices, so a write is visible in the input.
func TestTakeWhileAndDropWhileAreSubslices(t *testing.T) {
	vs := []int{1, 2, -1, 3}
	TakeWhile(vs, func(v int) bool { return v > 0 })[0] = 9
	if vs[0] != 9 {
		t.Errorf("TakeWhile copied rather than viewing: %v", vs)
	}
	DropWhile(vs, func(v int) bool { return v != -1 })[0] = 8
	if vs[2] != 8 {
		t.Errorf("DropWhile copied rather than viewing: %v", vs)
	}
}

// The taken run is capped, so appending to it cannot overwrite the
// element that failed the predicate.
func TestTakeWhileIsCapped(t *testing.T) {
	vs := []int{1, 2, -1, 3}
	taken := TakeWhile(vs, func(v int) bool { return v > 0 })
	taken = append(taken, 9)
	_ = taken
	if vs[2] != -1 {
		t.Errorf("an append to the taken run overwrote the input: %v", vs)
	}
}

// A slice with spare capacity: what an append to a view could reach.
func spareCapacitySlice() []int {
	backing := []int{1, 2, 3, 100, 101, 102, 103, 104}
	return backing[:3]
}

// The Concern row: "Go returns a view of the caller's own array, capped so
// an append to it allocates".
func TestTakeWhileViewIsCappedOnEveryPath(t *testing.T) {
	tests := []struct {
		name string
		pred func(int) bool
		want []int
	}{
		{"stops early", func(v int) bool { return v < 2 }, []int{1}},
		{"takes nothing", func(int) bool { return false }, []int{}},
		{"takes everything", func(int) bool { return true }, []int{1, 2, 3}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			vs := spareCapacitySlice()
			backing := vs[:8]
			before := slices.Clone(backing)
			got := TakeWhile(vs, tt.pred)
			if !slices.Equal(got, tt.want) {
				t.Errorf("TakeWhile = %v, want %v", got, tt.want)
			}
			if cap(got) != len(got) {
				t.Errorf("cap = %d for a view of %d: not capped", cap(got), len(got))
			}
			_ = append(got, 999)
			if !slices.Equal(backing, before) {
				t.Errorf("an append to the view overwrote the caller's array: %v", backing)
			}
		})
	}
}

func TestDropWhileViewIsCappedOnEveryPath(t *testing.T) {
	tests := []struct {
		name string
		pred func(int) bool
		want []int
	}{
		{"keeps a tail", func(v int) bool { return v < 2 }, []int{2, 3}},
		{"keeps everything", func(int) bool { return false }, []int{1, 2, 3}},
		{"keeps nothing", func(int) bool { return true }, []int{}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			vs := spareCapacitySlice()
			backing := vs[:8]
			before := slices.Clone(backing)
			got := DropWhile(vs, tt.pred)
			if !slices.Equal(got, tt.want) {
				t.Errorf("DropWhile = %v, want %v", got, tt.want)
			}
			if cap(got) != len(got) {
				t.Errorf("cap = %d for a view of %d: not capped", cap(got), len(got))
			}
			_ = append(got, 999)
			if !slices.Equal(backing, before) {
				t.Errorf("an append to the view overwrote the caller's array: %v", backing)
			}
		})
	}
}
