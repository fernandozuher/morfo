package morfonullish

// OrIfNil returns the first non-nil pointer in vs, or nil if there is
// none.
//
// Pure null-coalescing, which is what separates it from [OrIfFalsy]: only nil
// triggers the fallback. A pointer to the zero value, to an empty string
// or to false is a present value and is returned as-is.
//
// It takes pointers because nil is the only thing Go lets a generic
// function test for absence, and only nilable types have one. A bare
// [OrIfFalsy]-shaped signature over comparable cannot express this: there, the
// zero value and "absent" are the same bit pattern, so OrIfFalsy(0, 10) has to
// treat 0 as missing. The C port's morfo_or_if_nullptr has the same shape
// for the same reason, and Rust's takes []Option<T>.
//
//	zero := 0
//	OrIfNil[int](nil, &zero)       // returns &zero, not the fallback
//	OrIfNil[int](nil, nil)         // returns nil
//	*OrIfNil(nil, &a, &b)          // first of a, b that was supplied
func OrIfNil[T any](vs ...*T) *T {
	for _, v := range vs {
		if v != nil {
			return v
		}
	}
	return nil
}
