package morfocollections

import (
	"fmt"
	"slices"
	"testing"
)

func TestWindows(t *testing.T) {
	tests := []struct {
		name string
		vs   []int
		n    int
		want []string
	}{
		{"pairs", []int{1, 2, 3}, 2, []string{"[1 2]", "[2 3]"}},
		{"triples", []int{1, 2, 3, 4}, 3, []string{"[1 2 3]", "[2 3 4]"}},
		{"singles", []int{1, 2}, 1, []string{"[1]", "[2]"}},
		{"the whole slice", []int{1, 2}, 2, []string{"[1 2]"}},
		{"n greater than the length", []int{1, 2}, 3, nil},
		{"empty input", []int{}, 1, nil},
		{"nil input", nil, 2, nil},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			var got []string
			for window := range Windows(tt.vs, tt.n) {
				got = append(got, fmt.Sprint(window))
			}
			if !slices.Equal(got, tt.want) {
				t.Errorf("Windows(%v, %d) = %v, want %v", tt.vs, tt.n, got, tt.want)
			}
		})
	}
}

func TestWindowsCount(t *testing.T) {
	vs := []int{1, 2, 3, 4, 5}
	for n := 1; n <= len(vs); n++ {
		want := len(vs) - n + 1
		if got := len(slices.Collect(Windows(vs, n))); got != want {
			t.Errorf("Windows(vs, %d) yielded %d, want %d", n, got, want)
		}
	}
}

// The doc comment promises subslices of the caller's own array, so a
// write through a window is visible in the input.
func TestWindowsAliasTheInput(t *testing.T) {
	vs := []int{1, 2, 3}
	for window := range Windows(vs, 2) {
		window[0] = 9
		break
	}
	if vs[0] != 9 {
		t.Errorf("a write through a window left the input as %v; windows must alias it", vs)
	}
}

// The windows are capped, so appending to one cannot reach past its own
// end into the next.
func TestWindowsAreCapped(t *testing.T) {
	vs := []int{1, 2, 3}
	for window := range Windows(vs, 2) {
		window = append(window, 9)
		_ = window
		break
	}
	if !slices.Equal(vs, []int{1, 2, 3}) {
		t.Errorf("an append to a window overwrote the input: %v", vs)
	}
}

func TestWindowsStopsEarly(t *testing.T) {
	seen := 0
	for range Windows([]int{1, 2, 3, 4}, 2) {
		seen++
		break
	}
	if seen != 1 {
		t.Errorf("a break took %d windows, want 1", seen)
	}
}

func TestWindowsNonPositiveSizePanics(t *testing.T) {
	for _, n := range []int{0, -1} {
		func() {
			defer func() {
				if recover() == nil {
					t.Errorf("Windows with size %d did not panic", n)
				}
			}()
			Windows([]int{1}, n)
		}()
	}
}

func TestWindowsNamedSliceType(t *testing.T) {
	type ints []int
	var vs ints = []int{1, 2, 3}
	for window := range Windows(vs, 2) {
		var _ ints = window // the element type is preserved, as ~[]E promises
		break
	}
}
