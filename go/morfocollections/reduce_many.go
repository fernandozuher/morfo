package morfocollections

import "iter"

// ReduceMany2 runs both folds over values in one pass, returning their
// results positionally, each keeping its own accumulator type. Folds are
// given as alternating operation and seed arguments:
//
//	sum, joined := morfocollections.ReduceMany2(
//		slices.Values(morfoio.ReadLn[int]()),
//		func(a, v int) int { return a + v }, 0,
//		func(a string, v int) string { return a + strconv.Itoa(v) }, "",
//	)
//
// It takes an iter.Seq, not a slice, so a sequence that can only be
// consumed once still works; callers holding a slice pass
// slices.Values(vs). Empty input returns the seeds. One function per
// arity, 2 through 8.
//
// min and max are builtins in Go and cannot be passed as values, so a
// func literal or a named function is needed for those.
// See docs/modules/collections.md.
func ReduceMany2[T, A, B any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
) (A, B) {
	a, b := seedA, seedB

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
	}

	return a, b
}

// ReduceMany3 is ReduceMany2 with 3 folds.
func ReduceMany3[T, A, B, C any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
	opC func(C, T) C, seedC C,
) (A, B, C) {
	a, b, c := seedA, seedB, seedC

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
		c = opC(c, value)
	}

	return a, b, c
}

// ReduceMany4 is ReduceMany2 with 4 folds.
func ReduceMany4[T, A, B, C, D any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
	opC func(C, T) C, seedC C,
	opD func(D, T) D, seedD D,
) (A, B, C, D) {
	a, b, c, d := seedA, seedB, seedC, seedD

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
		c = opC(c, value)
		d = opD(d, value)
	}

	return a, b, c, d
}

// ReduceMany5 is ReduceMany2 with 5 folds.
func ReduceMany5[T, A, B, C, D, E any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
	opC func(C, T) C, seedC C,
	opD func(D, T) D, seedD D,
	opE func(E, T) E, seedE E,
) (A, B, C, D, E) {
	a, b, c, d, e := seedA, seedB, seedC, seedD, seedE

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
		c = opC(c, value)
		d = opD(d, value)
		e = opE(e, value)
	}

	return a, b, c, d, e
}

// ReduceMany6 is ReduceMany2 with 6 folds.
func ReduceMany6[T, A, B, C, D, E, F any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
	opC func(C, T) C, seedC C,
	opD func(D, T) D, seedD D,
	opE func(E, T) E, seedE E,
	opF func(F, T) F, seedF F,
) (A, B, C, D, E, F) {
	a, b, c, d, e, f := seedA, seedB, seedC, seedD, seedE, seedF

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
		c = opC(c, value)
		d = opD(d, value)
		e = opE(e, value)
		f = opF(f, value)
	}

	return a, b, c, d, e, f
}

// ReduceMany7 is ReduceMany2 with 7 folds.
func ReduceMany7[T, A, B, C, D, E, F, G any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
	opC func(C, T) C, seedC C,
	opD func(D, T) D, seedD D,
	opE func(E, T) E, seedE E,
	opF func(F, T) F, seedF F,
	opG func(G, T) G, seedG G,
) (A, B, C, D, E, F, G) {
	a, b, c, d, e, f, g := seedA, seedB, seedC, seedD, seedE, seedF, seedG

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
		c = opC(c, value)
		d = opD(d, value)
		e = opE(e, value)
		f = opF(f, value)
		g = opG(g, value)
	}

	return a, b, c, d, e, f, g
}

// ReduceMany8 is ReduceMany2 with 8 folds.
func ReduceMany8[T, A, B, C, D, E, F, G, H any](
	values iter.Seq[T],
	opA func(A, T) A, seedA A,
	opB func(B, T) B, seedB B,
	opC func(C, T) C, seedC C,
	opD func(D, T) D, seedD D,
	opE func(E, T) E, seedE E,
	opF func(F, T) F, seedF F,
	opG func(G, T) G, seedG G,
	opH func(H, T) H, seedH H,
) (A, B, C, D, E, F, G, H) {
	a, b, c, d, e, f, g, h := seedA, seedB, seedC, seedD, seedE, seedF, seedG, seedH

	for value := range values {
		a = opA(a, value)
		b = opB(b, value)
		c = opC(c, value)
		d = opD(d, value)
		e = opE(e, value)
		f = opF(f, value)
		g = opG(g, value)
		h = opH(h, value)
	}

	return a, b, c, d, e, f, g, h
}
