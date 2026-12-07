package morfocollections

import (
	"slices"
	"testing"
)

func TestPartition(t *testing.T) {
	even := func(v int) bool { return v%2 == 0 }
	tests := []struct {
		name     string
		vs       []int
		pred     func(int) bool
		wantKept []int
		wantRest []int
	}{
		{"mixed", []int{1, 2, 3, 4}, even, []int{2, 4}, []int{1, 3}},
		{"order is kept in both groups", []int{4, 1, 2, 3}, even, []int{4, 2}, []int{1, 3}},
		{"all kept", []int{2, 4}, even, []int{2, 4}, nil},
		{"none kept", []int{1, 3}, even, nil, []int{1, 3}},
		{"empty", []int{}, even, nil, nil},
		{"nil", nil, even, nil, nil},
		{"always true", []int{1, 2}, func(int) bool { return true }, []int{1, 2}, nil},
		{"always false", []int{1, 2}, func(int) bool { return false }, nil, []int{1, 2}},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			before := slices.Clone(tt.vs)
			kept, rest := Partition(tt.vs, tt.pred)
			if !slices.Equal(kept, tt.wantKept) {
				t.Errorf("Partition(%v) kept %v, want %v", tt.vs, kept, tt.wantKept)
			}
			if !slices.Equal(rest, tt.wantRest) {
				t.Errorf("Partition(%v) left %v, want %v", tt.vs, rest, tt.wantRest)
			}
			if !slices.Equal(tt.vs, before) {
				t.Errorf("Partition modified its input: %v", tt.vs)
			}
		})
	}
}

func TestPartitionCallsThePredicateOncePerElement(t *testing.T) {
	calls := 0
	vs := []int{1, 2, 3, 4, 5}
	Partition(vs, func(v int) bool {
		calls++
		return v%2 == 0
	})
	if calls != len(vs) {
		t.Errorf("the predicate was called %d times, want %d", calls, len(vs))
	}
}

var partitionSink []int

func checkPartitionAllocs(t *testing.T, what string, want float64, f func()) {
	t.Helper()
	if got := testing.AllocsPerRun(20, f); got != want {
		t.Errorf("Partition, %s: %v allocations, want %v", what, got, want)
	}
}

// One allocation per group, none for a group that stays empty.
func TestCostPartitionOneAllocationPerGroup(t *testing.T) {
	even := func(v int) bool { return v%2 == 0 }
	all := func(int) bool { return true }
	none := func(int) bool { return false }
	for _, n := range []int{1, 2, 9, 1000, 2048, 100000} {
		vs := make([]int, n)
		for i := range vs {
			vs[i] = i
		}
		if n >= 2 {
			checkPartitionAllocs(t, "both groups", 2, func() {
				partitionSink, partitionSink = Partition(vs, even)
			})
		}
		checkPartitionAllocs(t, "one group", 1, func() {
			partitionSink, partitionSink = Partition(vs, all)
		})
		checkPartitionAllocs(t, "the other group", 1, func() {
			partitionSink, partitionSink = Partition(vs, none)
		})
	}
	checkPartitionAllocs(t, "nil input", 0, func() { partitionSink, partitionSink = Partition([]int(nil), even) })
}
