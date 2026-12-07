// Package morfonullish picks the first argument that holds something: one
// that is not its type's zero value (OrIfFalsy), or a pointer that is not
// nil (OrIfNil). See docs/modules/nullish.md.
package morfonullish

// OrIfFalsy returns the first argument that is not its type's zero value,
// or its last argument if every argument is — the zero value when there
// are no arguments. For most types that is a falsy check: false, 0, the
// empty string, and a nil pointer or interface. The last argument differs
// from the zero value only for a float's two zeroes.
//
// Falsy-aware, which is what separates it from [OrIfNil]: the zero value
// triggers the fallback here and does not there.
//
//	OrIfFalsy(0, 10)              // returns 10
//	OrIfFalsy("", "default")      // returns "default"
//	OrIfFalsy(false, true)        // returns true
//	OrIfFalsy[int]()              // returns 0
//
// The comparable constraint is what makes the zero comparison possible,
// and it is why slices and maps cannot be passed: they are not
// comparable, so an empty slice cannot be tested here the way it can in
// the dynamic ports.
func OrIfFalsy[T comparable](vs ...T) T {
	var zero T
	for _, v := range vs {
		if v != zero {
			return v
		}
	}
	if len(vs) > 0 {
		return vs[len(vs)-1]
	}
	return zero
}
