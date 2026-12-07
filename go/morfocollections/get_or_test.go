package morfocollections

import (
	"maps"
	"testing"
)

func TestGetOr(t *testing.T) {
	m := map[string]int{"a": 1, "zero": 0}
	tests := []struct {
		name     string
		key      string
		fallback int
		want     int
	}{
		{"a stored value", "a", 7, 1},
		{"a missing key", "b", 7, 7},
		{"a stored zero is returned, never replaced", "zero", 7, 0},
		{"the fallback may be the zero value too", "b", 0, 0},
	}
	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {
			if got := GetOr(m, tt.key, tt.fallback); got != tt.want {
				t.Errorf("GetOr(m, %q, %d) = %d, want %d", tt.key, tt.fallback, got, tt.want)
			}
		})
	}
}

func TestGetOrDoesNotModifyTheMap(t *testing.T) {
	m := map[string]int{"a": 1}
	before := maps.Clone(m)
	GetOr(m, "missing", 7)
	if !maps.Equal(m, before) {
		t.Errorf("GetOr modified the map: %v", m)
	}
}

func TestGetOrNilMap(t *testing.T) {
	var m map[string]int
	if got := GetOr(m, "a", 7); got != 7 {
		t.Errorf("GetOr on a nil map = %d, want the fallback 7", got)
	}
}

func TestGetOrStoredNilPointer(t *testing.T) {
	fallback := &struct{}{}
	m := map[string]*struct{}{"nil": nil}
	if got := GetOr(m, "nil", fallback); got != nil {
		t.Error("GetOr replaced a stored nil, which is a value the map holds")
	}
}

func TestGetOrNamedMapType(t *testing.T) {
	type counts map[string]int
	m := counts{"a": 1}
	if got := GetOr(m, "a", 0); got != 1 {
		t.Errorf("GetOr on a named map type = %d, want 1", got)
	}
}
