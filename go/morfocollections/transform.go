package morfocollections

// Transform applies f to every element of vs in place and returns vs, so
// a call can be chained; the caller's own slice is modified either way.
// An empty or nil vs comes back unchanged.
//
// The in-place sibling of a map, which returns a new collection: Ruby
// spells it map!, Java List.replaceAll, Rust iter_mut().for_each. Go
// writes the index loop by hand. The element type is unchanged — this is
// not a map, which may change it.
//
// Front to back, so an f reading vs sees the elements it has already
// written. O(len(vs)) calls and no allocation.
//
// Usage:
//
//	arr := morfocollections.Transform(morfoio.ReadLn[int](), morfomath.Abs)
func Transform[S ~[]E, E any](vs S, f func(E) E) S {
	for i, v := range vs {
		vs[i] = f(v)
	}
	return vs
}
