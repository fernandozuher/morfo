package morfomath

import (
	"fmt"
	"math/bits"
)

// ModPow returns base raised to exp, modulo mod, without ever building
// the power: square and multiply, taking the remainder after every
// product. ModPow(3, 200, 1000000007) never holds anything wider than a
// product of two residues.
//
// The result is always in [0, mod): a negative base is reduced first, so
// ModPow(-2, 3, 5) is 2, Python's answer, not the -3 a remainder of -8
// would give. An exp of 0 gives 1 % mod — 1, or 0 when mod is 1.
//
// Go has no route to it short of big.Int.Exp, three allocations to raise
// one int, and the hand-written loop is right only while mod² fits the
// type. Here every product is taken in 128 bits with bits.Mul64 and
// reduced with bits.Rem64, so no mod the type holds can overflow —
// a 64-bit hash modulus near 2⁶³ included.
//
// mod must be at least 1 and exp at least 0 — a modular inverse, which
// is what a negative exponent means in Python, is not this operation.
// Either one outside its range panics, as slices.Max does on an empty
// slice.
//
// O(log exp) multiplications, no allocation.
//
// Usage:
//
//	fmt.Println(morfomath.ModPow(base, exp, 1_000_000_007))
func ModPow[T Integer](base, exp, mod T) T {
	if mod < 1 {
		panic(fmt.Sprintf("morfomath.ModPow: modulus %d is below 1", mod))
	}
	if exp < 0 {
		panic(fmt.Sprintf("morfomath.ModPow: exponent %d is negative", exp))
	}
	residue := base % mod
	if residue < 0 {
		residue += mod
	}
	m, b, e := uint64(mod), uint64(residue), uint64(exp)
	result := 1 % m
	for e > 0 {
		if e&1 == 1 {
			result = mulMod(result, b, m)
		}
		b = mulMod(b, b, m)
		e >>= 1
	}
	return T(result)
}

// mulMod returns a*b mod m for a and b already below m, the product held
// in 128 bits so that it never wraps. Its high word is below m, which is
// what bits.Rem64 needs to divide it without panicking.
func mulMod(a, b, m uint64) uint64 {
	hi, lo := bits.Mul64(a, b)
	return bits.Rem64(hi, lo, m)
}
