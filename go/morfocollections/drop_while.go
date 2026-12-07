package morfocollections

// DropWhile returns everything after the longest leading run of vs
// satisfying pred — TakeWhile's remainder, so the two together are vs,
// in order. An empty or nil vs gives an empty result, and pred is called
// once per element up to and including the first failure, never after.
//
// The eager slice counterpart of Iterator::skip_while in Rust and
// Stream.dropWhile in Java, neither of which Go has in any form.
//
// The result is a subslice, so it aliases the caller's own array and
// nothing is allocated. Its capacity is clipped to its length, so an
// append to it allocates rather than reaching past vs into that array.
// Clone it with slices.Clone where that matters.
//
// Usage:
//
//	body := morfocollections.DropWhile(morfoio.ReadLn[string](),
//		func(line string) bool { return line == "" })
func DropWhile[S ~[]E, E any](vs S, pred func(E) bool) S {
	for i, v := range vs {
		if !pred(v) {
			return vs[i:len(vs):len(vs)]
		}
	}
	return vs[len(vs):len(vs):len(vs)]
}
