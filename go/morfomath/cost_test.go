package morfomath

import (
	"slices"
	"testing"
)

// The cost rows of docs/modules/math.md, counted with AllocsPerRun.
// Multiplications and comparisons cannot be hooked for a built-in number;
// what the doc promises of them is held by the exponents that no linear
// loop could finish (TestPowEnormousExponents) and in go/internal/local.

const runs = 20

var (
	sinkInt     int
	sinkInt8    int8
	sinkUint64  uint64
	sinkFloat64 float64
	sinkFloat32 float32
)

func ascending(n int) []int {
	s := make([]int, n)
	for i := range s {
		s[i] = i
	}
	return s
}

func checkNoAllocs(t *testing.T, what string, f func()) {
	t.Helper()
	if got := testing.AllocsPerRun(runs, f); got != 0 {
		t.Errorf("%s made %v allocations, want none", what, got)
	}
}

func TestCostScalarsAllocateNothing(t *testing.T) {
	checkNoAllocs(t, "Abs", func() { sinkInt = Abs(sinkInt - 5) })
	checkNoAllocs(t, "Sign", func() { sinkInt = Sign(sinkInt - 5) })
	checkNoAllocs(t, "SaturatingAdd int", func() { sinkInt = SaturatingAdd(sinkInt, 5) })
	checkNoAllocs(t, "SaturatingSub int", func() { sinkInt = SaturatingSub(sinkInt, 5) })
	checkNoAllocs(t, "SaturatingAdd int8", func() { sinkInt8 = SaturatingAdd(sinkInt8, 5) })
	checkNoAllocs(t, "SaturatingSub uint64", func() { sinkUint64 = SaturatingSub(sinkUint64, 5) })
	checkNoAllocs(t, "Pow", func() { sinkInt = Pow(3, 1<<40) })
	checkNoAllocs(t, "ModPow", func() { sinkUint64 = ModPow[uint64](3, 1<<40, 1<<63-1) })
}

func TestCostFoldsOverSlicesAllocateNothing(t *testing.T) {
	vs := []int{12, 18, 24}
	checkNoAllocs(t, "Gcd", func() { sinkInt = Gcd(vs) })
	checkNoAllocs(t, "Lcm", func() { sinkInt = Lcm(vs) })
	checkNoAllocs(t, "Sum int", func() { sinkInt = Sum(vs) })
	checkNoAllocs(t, "MinMax", func() { sinkInt, sinkInt = MinMax(vs) })
}

// The sequences themselves are built once; the folds add nothing per item.
func TestCostSeqFoldsDoNotGrowWithN(t *testing.T) {
	seq100, seq200 := slices.Values(ascending(100)), slices.Values(ascending(200))
	first := testing.AllocsPerRun(runs, func() { sinkInt = SumSeq(seq100) })
	second := testing.AllocsPerRun(runs, func() { sinkInt = SumSeq(seq200) })
	if first != second || first > 4 {
		t.Errorf("SumSeq allocated %v at n=100 and %v at n=200", first, second)
	}
	for _, n := range []int{100, 200} {
		seq := slices.Values(ascending(n))
		checkNoAllocs(t, "MaxSeq", func() { sinkInt = MaxSeq(seq) })
		checkNoAllocs(t, "MinSeq", func() { sinkInt = MinSeq(seq) })
	}
}

// "The other ports grow a list, which stays a few elements long in
// practice": allocations are the list's doublings, the same at n and at 2n.
func TestCostFloatSumAllocationsDoNotGrowWithN(t *testing.T) {
	floats := func(n int) []float64 {
		s := make([]float64, n)
		for i := range s {
			s[i] = 0.1 + float64(i%3)
		}
		return s
	}
	at1000, at2000 := floats(1000), floats(2000)
	first := testing.AllocsPerRun(runs, func() { sinkFloat64 = Sum(at1000) })
	second := testing.AllocsPerRun(runs, func() { sinkFloat64 = Sum(at2000) })
	if first != second || first > 8 {
		t.Errorf("float Sum allocated %v at n=1000 and %v at n=2000", first, second)
	}
	f32 := make([]float32, 500)
	for i := range f32 {
		f32[i] = 0.1
	}
	if got := testing.AllocsPerRun(runs, func() { sinkFloat32 = Sum(f32) }); got > 8 {
		t.Errorf("float32 Sum allocated %v", got)
	}
}
