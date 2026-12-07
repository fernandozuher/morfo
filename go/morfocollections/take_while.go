package morfocollections

// TakeWhile returns the longest leading run of vs satisfying pred. An
// empty or nil vs gives an empty result, and pred is called once per
// element up to and including the first failure, never after.
//
// The eager slice counterpart of Iterator::take_while in Rust and
// Stream.takeWhile in Java, neither of which Go has in any form.
// TakeWhile and DropWhile cover vs between them: the two together are
// vs, in order.
//
// The result is a subslice, so it aliases the caller's own array and
// nothing is allocated. Its capacity is clipped to its length, so an
// append to it allocates rather than overwriting what follows in that
// array. Clone it with slices.Clone where that matters.
//
// Usage:
//
//	rising := morfocollections.TakeWhile(morfoio.ReadLn[int](),
//		func(v int) bool { return v > 0 })
func TakeWhile[S ~[]E, E any](vs S, pred func(E) bool) S {
	for i, v := range vs {
		if !pred(v) {
			return vs[:i:i]
		}
	}
	return vs[:len(vs):len(vs)]
}
