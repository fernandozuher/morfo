package morfoio

import (
	"strings"
)

// ReadLn splits a line on whitespace and parses each token into T. Blank
// lines are skipped, and end of input panics — same line semantics as
// every other port.
//
// Usage:
//
//	vec := morfoio.ReadLn[int]()
func ReadLn[T any]() []T {
	fields := strings.Fields(nextLine())

	out := make([]T, len(fields))
	for i, f := range fields {
		parse(f, &out[i])
	}
	return out
}

// ReadLnSet is ReadLn but deduplicated into a set.
//
// Usage:
//
//	s := morfoio.ReadLnSet[string]()
func ReadLnSet[T comparable]() map[T]struct{} {
	set := make(map[T]struct{})
	for _, v := range ReadLn[T]() {
		set[v] = struct{}{}
	}
	return set
}
