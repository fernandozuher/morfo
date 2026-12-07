package morfocollections

import (
	"slices"
	"testing"
)

func TestTransform(t *testing.T) {
	double := func(v int) int { return v * 2 }
	tests := []struct {
		name string
		vs   []int
		f    func(int) int
		want []int
	}{
		{"doubled", []int{1, 2, 3}, double, []int{2, 4, 6}},
		{"single element", []int{4}, double, []int{8}},
		{"empty", []int{}, double, []int{}},
		{"nil", nil, double, nil},
		{"identity", []int{1, 2}, func(v int) int { return v }, []int{1, 2}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			got := Transform(tt.vs, tt.f)
			if !slices.Equal(got, tt.want) {
				t.Errorf("Transform(%v) = %v, want %v", tt.vs, got, tt.want)
			}
			if !slices.Equal(tt.vs, tt.want) {
				t.Errorf("Transform left the input as %v, want %v — it works in place", tt.vs, tt.want)
			}
		})
	}
}

func TestTransformReturnsTheInput(t *testing.T) {
	vs := []int{1, 2, 3}
	got := Transform(vs, func(v int) int { return v })
	if len(got) != len(vs) || &got[0] != &vs[0] {
		t.Error("Transform returned a different slice, not the input it modified")
	}
}

func TestTransformRunsFrontToBack(t *testing.T) {
	var seen []int
	Transform([]int{1, 2, 3}, func(v int) int {
		seen = append(seen, v)
		return v
	})
	if !slices.Equal(seen, []int{1, 2, 3}) {
		t.Errorf("the elements were visited as %v, want front to back", seen)
	}
}

func TestTransformNamedSliceType(t *testing.T) {
	type ints []int
	var vs ints = []int{1, 2}
	var got ints = Transform(vs, func(v int) int { return v + 1 })
	if !slices.Equal(got, ints{2, 3}) {
		t.Errorf("Transform on a named slice type gave %v", got)
	}
}
