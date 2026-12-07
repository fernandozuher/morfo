package morfomath

import (
	"math"
	"reflect"
)

// exactSum adds float64 values without rounding error: partials holds
// the running total as non-overlapping floats, which together are its
// exact value (Shewchuk's expansion, the method of Python's math.fsum).
type exactSum struct {
	partials   []float64
	special    float64
	hasSpecial bool
}

// add takes one more value. An infinity or a NaN, or a total past the
// range of a float64, ends the exact count: from there the answer is
// what a plain loop would give.
func (s *exactSum) add(x float64) {
	if s.hasSpecial {
		s.special += x
		return
	}
	if math.IsInf(x, 0) || math.IsNaN(x) {
		s.special, s.hasSpecial = x, true
		return
	}
	i := 0
	for _, y := range s.partials {
		if math.Abs(x) < math.Abs(y) {
			x, y = y, x
		}
		hi := x + y
		if math.IsInf(hi, 0) {
			s.special, s.hasSpecial = hi, true
			return
		}
		if lo := y - (hi - x); lo != 0 {
			s.partials[i] = lo
			i++
		}
		x = hi
	}
	s.partials = append(s.partials[:i], x)
}

// round returns the exact value rounded to a float64, what was left out
// of it (its sign is the side the true value lies on) and how many
// partials lay below that.
func (s *exactSum) round() (hi, lo float64, n int) {
	n = len(s.partials)
	if n == 0 {
		return 0, 0, 0
	}
	n--
	hi = s.partials[n]
	for n > 0 {
		x := hi
		n--
		y := s.partials[n]
		hi = x + y
		lo = y - (hi - x)
		if lo != 0 {
			break
		}
	}
	return hi, lo, n
}

func (s *exactSum) float64() float64 {
	if s.hasSpecial {
		return s.special
	}
	hi, lo, n := s.round()
	// Rounding hi found a tie, and what lies below it breaks the tie.
	if n > 0 && (lo < 0 && s.partials[n-1] < 0 || lo > 0 && s.partials[n-1] > 0) {
		y := lo * 2
		x := hi + y
		if y == x-hi {
			hi = x
		}
	}
	return hi
}

// float32 rounds once, to float32. The float64 is first rounded to odd:
// where something was left below it and its last bit is even, it moves
// one step toward the true value. A float64 whose last bit is odd is
// never the midpoint of two float32s, and stays, so the second rounding
// cannot be decided wrongly.
func (s *exactSum) float32() float32 {
	if s.hasSpecial {
		return float32(s.special)
	}
	hi, lo, _ := s.round()
	if lo != 0 && !math.IsInf(hi, 0) && math.Float64bits(hi)&1 == 0 {
		toward := 1
		if lo < 0 {
			toward = -1
		}
		hi = math.Nextafter(hi, math.Inf(toward))
	}
	return float32(hi)
}

// isFloat reports whether T is one of the floating-point types: only
// those divide 1 by 2 and keep something. The compiler folds it to a
// constant for each type, which a question to reflect is not: an integer
// sum would pay for the call.
func isFloat[T Number]() bool {
	var one T = 1
	return one/2 != 0
}

func exactResult[T Number](s *exactSum) T {
	if reflect.TypeFor[T]().Kind() == reflect.Float32 {
		return T(s.float32())
	}
	return T(s.float64())
}
