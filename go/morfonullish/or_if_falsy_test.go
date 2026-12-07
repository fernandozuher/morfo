package morfonullish

import (
	"math"
	"testing"
)

// A float's zero, whichever sign it has, and a NaN, which is truthy in
// all ten ports.
func TestOrIfFalsyFloatEdges(t *testing.T) {
	negZero := math.Copysign(0, -1)
	if got := OrIfFalsy(negZero, 1.0); got != 1 {
		t.Errorf("OrIfFalsy(-0, 1) = %v, want 1", got)
	}
	if got := OrIfFalsy(0.0, negZero); !math.Signbit(got) {
		t.Errorf("OrIfFalsy(0, -0) = %v, want its last argument, -0", got)
	}
	if got := OrIfFalsy(negZero, 0.0); math.Signbit(got) {
		t.Errorf("OrIfFalsy(-0, 0) = %v, want its last argument, 0", got)
	}
	if got := OrIfFalsy(negZero); !math.Signbit(got) {
		t.Errorf("OrIfFalsy(-0) = %v, want its last argument, -0", got)
	}
	if got := OrIfFalsy(math.NaN(), 1.0); !math.IsNaN(got) {
		t.Errorf("OrIfFalsy(NaN, 1) = %v, want NaN", got)
	}
	if got := OrIfFalsy(float32(math.NaN()), 1); !math.IsNaN(float64(got)) {
		t.Errorf("float32 OrIfFalsy(NaN, 1) = %v, want NaN", got)
	}
}
