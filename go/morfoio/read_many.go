package morfoio

// Read2 through Read8 read consecutive whitespace-delimited tokens, one
// per type parameter, and return them as multiple values — the morfo
// spelling of one scanf/cin-chain line. Same stream semantics as Read,
// repeated left to right; tokens may span lines.
//
// One function per arity because Go has no variadic type parameters,
// the same constraint that shapes ReduceMany2…ReduceMany8.
//
// Usage:
//
//	x1, v1, x2, v2 := morfoio.Read4[int, int, int, int]()
func Read2[A, B any]() (A, B) {
	a := Read[A]()
	b := Read[B]()
	return a, b
}

func Read3[A, B, C any]() (A, B, C) {
	a := Read[A]()
	b := Read[B]()
	c := Read[C]()
	return a, b, c
}

func Read4[A, B, C, D any]() (A, B, C, D) {
	a := Read[A]()
	b := Read[B]()
	c := Read[C]()
	d := Read[D]()
	return a, b, c, d
}

func Read5[A, B, C, D, E any]() (A, B, C, D, E) {
	a := Read[A]()
	b := Read[B]()
	c := Read[C]()
	d := Read[D]()
	e := Read[E]()
	return a, b, c, d, e
}

func Read6[A, B, C, D, E, F any]() (A, B, C, D, E, F) {
	a := Read[A]()
	b := Read[B]()
	c := Read[C]()
	d := Read[D]()
	e := Read[E]()
	f := Read[F]()
	return a, b, c, d, e, f
}

func Read7[A, B, C, D, E, F, G any]() (A, B, C, D, E, F, G) {
	a := Read[A]()
	b := Read[B]()
	c := Read[C]()
	d := Read[D]()
	e := Read[E]()
	f := Read[F]()
	g := Read[G]()
	return a, b, c, d, e, f, g
}

func Read8[A, B, C, D, E, F, G, H any]() (A, B, C, D, E, F, G, H) {
	a := Read[A]()
	b := Read[B]()
	c := Read[C]()
	d := Read[D]()
	e := Read[E]()
	f := Read[F]()
	g := Read[G]()
	h := Read[H]()
	return a, b, c, d, e, f, g, h
}
