using System.Numerics;
using Morfo.Math;
using Xunit;

namespace Morfo.Tests;

public class MathTests
{
    private static readonly int[] IntEdges = [int.MinValue, int.MinValue + 1, -6, -2, -1, 0, 1, 2, 6, 7, int.MaxValue - 1, int.MaxValue];

    private static readonly long[] LongEdges =
        [long.MinValue, long.MinValue + 1, int.MinValue, -6, -2, -1, 0, 1, 2, 6, 7, int.MaxValue, long.MaxValue - 1, long.MaxValue];

    private static readonly int[][] SmallSequences = Sources.AllArrays(4, -6, -1, 0, 1, 4, 6).ToArray();

    /// The gcd of a list by BigInteger, the signed minimum of `bits` written as itself.
    private static BigInteger TrueGcd(IEnumerable<BigInteger> values) =>
        values.Aggregate(BigInteger.Zero, BigInteger.GreatestCommonDivisor);

    private static int ExpectedGcd(IEnumerable<int> values)
    {
        BigInteger gcd = TrueGcd(values.Select(v => (BigInteger)v));
        return gcd == BigInteger.Pow(2, 31) ? int.MinValue : (int)gcd;
    }

    private static long ExpectedGcd(IEnumerable<long> values)
    {
        BigInteger gcd = TrueGcd(values.Select(v => (BigInteger)v));
        return gcd == BigInteger.Pow(2, 63) ? long.MinValue : (long)gcd;
    }

    /// One step of the fold: the true lcm of the two, wrapped to `bits`, its absolute taken.
    private static BigInteger LcmStep(BigInteger accumulator, BigInteger value, int bits)
    {
        if (value.IsZero)
        {
            return BigInteger.Zero;
        }
        BigInteger lcm = BigInteger.Abs(accumulator * value) / BigInteger.GreatestCommonDivisor(accumulator, value);
        BigInteger modulus = BigInteger.Pow(2, bits);
        BigInteger wrapped = ((lcm % modulus) + modulus) % modulus;
        if (wrapped >= modulus / 2)
        {
            wrapped -= modulus;
        }
        return wrapped < 0 && wrapped != -(modulus / 2) ? -wrapped : wrapped;
    }

    private static BigInteger ExpectedLcm(IEnumerable<BigInteger> values, int bits)
    {
        BigInteger accumulator = BigInteger.One;
        foreach (BigInteger value in values)
        {
            accumulator = LcmStep(accumulator, value, bits);
            if (value.IsZero)
            {
                break;
            }
        }
        return accumulator;
    }

    // ------------------------------------------------------------ Gcd

    [Fact]
    public void GcdOfNothingIsZero()
    {
        Assert.Equal(0, Array.Empty<int>().Gcd());
        Assert.Equal(0L, Array.Empty<long>().Gcd());
    }

    [Fact]
    public void GcdOfZerosIsZeroAndZeroLeavesTheOther()
    {
        Assert.Equal(0, new[] { 0, 0 }.Gcd());
        Assert.Equal(6, new[] { 0, 6 }.Gcd());
        Assert.Equal(6, new[] { 6, 0 }.Gcd());
        Assert.Equal(6L, new[] { 6L, 0L }.Gcd());
    }

    [Fact]
    public void GcdIsNeverNegative()
    {
        Assert.Equal(2, new[] { -4, 6 }.Gcd());
        Assert.Equal(2, new[] { 4, -6 }.Gcd());
        Assert.Equal(6, new[] { -6 }.Gcd());
        Assert.Equal(2L, new[] { -4L, -6L }.Gcd());
    }

    [Fact]
    public void GcdOfTheSignedMinimumKeepsItsOwnValue()
    {
        Assert.Equal(int.MinValue, new[] { int.MinValue }.Gcd());
        Assert.Equal(int.MinValue, new[] { int.MinValue, 0 }.Gcd());
        Assert.Equal(int.MinValue, new[] { int.MinValue, int.MinValue }.Gcd());
        Assert.Equal(long.MinValue, new[] { long.MinValue }.Gcd());
        Assert.Equal(long.MinValue, new[] { 0L, long.MinValue }.Gcd());
        Assert.Equal(long.MinValue, new[] { long.MinValue, long.MinValue }.Gcd());
    }

    [Fact]
    public void GcdOfTheSignedMinimumWithMinusOneDoesNotOverflowTheDivide()
    {
        Assert.Equal(1, new[] { int.MinValue, -1 }.Gcd());
        Assert.Equal(1, new[] { -1, int.MinValue }.Gcd());
        Assert.Equal(1L, new[] { long.MinValue, -1L }.Gcd());
        Assert.Equal(1L, new[] { -1L, long.MinValue }.Gcd());
    }

    [Fact]
    public void GcdOverIntsAgreesWithBigIntegerOnEveryEdgePairAndTriple()
    {
        foreach (int a in IntEdges)
        {
            foreach (int b in IntEdges)
            {
                Assert.Equal(ExpectedGcd([a, b]), new[] { a, b }.Gcd());
                foreach (int c in IntEdges)
                {
                    Assert.Equal(ExpectedGcd([a, b, c]), new[] { a, b, c }.Gcd());
                }
            }
        }
    }

    [Fact]
    public void GcdOverLongsAgreesWithBigIntegerOnEveryEdgePairAndTriple()
    {
        foreach (long a in LongEdges)
        {
            foreach (long b in LongEdges)
            {
                Assert.Equal(ExpectedGcd([a, b]), new[] { a, b }.Gcd());
                foreach (long c in LongEdges)
                {
                    Assert.Equal(ExpectedGcd([a, b, c]), new[] { a, b, c }.Gcd());
                }
            }
        }
    }

    [Fact]
    public void GcdOverSmallSequencesAgreesWithBigInteger()
    {
        foreach (int[] values in SmallSequences)
        {
            Assert.Equal(ExpectedGcd(values), values.Gcd());
            Assert.Equal(ExpectedGcd(values.Select(v => (long)v)), values.Select(v => (long)v).Gcd());
        }
    }

    [Fact]
    public void GcdStopsAtTheFirstPrefixWhoseGcdIsOneAndClosesTheSource()
    {
        var ints = new Once<int>(new[] { 6, 4, 3 }.Concat(Sources.Naturals()));
        Assert.Equal(1, ints.Gcd());
        Assert.Equal(3, ints.MoveNexts);
        Assert.Equal(1, ints.Disposes);

        var longs = new Once<long>(new[] { 3L, 2L }.Concat(Sources.Naturals().Select(i => (long)i)));
        Assert.Equal(1L, longs.Gcd());
        Assert.Equal(2, longs.MoveNexts);
    }

    [Fact]
    public void GcdWalksASourceThatNeverReachesOneToTheEndOnce()
    {
        var source = Sources.Once(4, 8, 12);
        Assert.Equal(4, source.Gcd());
        Assert.Equal(1, source.Enumerations);
        Assert.Equal(3, source.Yielded);
    }

    // ------------------------------------------------------------ Lcm

    [Fact]
    public void LcmOfNothingIsOne()
    {
        Assert.Equal(1, Array.Empty<int>().Lcm());
        Assert.Equal(1L, Array.Empty<long>().Lcm());
    }

    [Fact]
    public void AnyZeroMakesTheLcmZero()
    {
        Assert.Equal(0, new[] { 3, 0, 5 }.Lcm());
        Assert.Equal(0L, new[] { 0L, 5L }.Lcm());
        Assert.Equal(0, new[] { int.MinValue, 0 }.Lcm());
    }

    [Fact]
    public void LcmStopsAtTheFirstZeroAndClosesTheSource()
    {
        var ints = new Once<int>(new[] { 2, 0 }.Concat(Sources.Naturals()));
        Assert.Equal(0, ints.Lcm());
        Assert.Equal(2, ints.MoveNexts);
        Assert.Equal(1, ints.Disposes);

        var longs = new Once<long>(new[] { 0L }.Concat(Sources.Naturals().Select(i => (long)i)));
        Assert.Equal(0L, longs.Lcm());
        Assert.Equal(1, longs.MoveNexts);
    }

    [Fact]
    public void LcmIsNeverNegative()
    {
        Assert.Equal(12, new[] { -4, 6 }.Lcm());
        Assert.Equal(12, new[] { 4, -6 }.Lcm());
        Assert.Equal(4L, new[] { -4L }.Lcm());
    }

    [Fact]
    public void LcmOfTheSignedMinimumKeepsItsOwnValue()
    {
        Assert.Equal(int.MinValue, new[] { int.MinValue }.Lcm());
        Assert.Equal(int.MinValue, new[] { int.MinValue, int.MinValue }.Lcm());
        Assert.Equal(long.MinValue, new[] { long.MinValue }.Lcm());
    }

    [Fact]
    public void LcmDividesBeforeItMultipliesSoAnAnswerThatFitsIsExact()
    {
        Assert.Equal(1 << 30, new[] { 1 << 30, 1 << 30 }.Lcm());
        Assert.Equal(1 << 30, new[] { 1 << 29, 1 << 30 }.Lcm());
        Assert.Equal(int.MaxValue, new[] { int.MaxValue, int.MaxValue }.Lcm());
        Assert.Equal(1L << 62, new[] { 1L << 62, 1L << 62 }.Lcm());
        Assert.Equal(long.MaxValue, new[] { long.MaxValue, long.MaxValue }.Lcm());
        // 2147483647 * 2147483646 fits a long only because the gcd of the two is 1.
        Assert.Equal(2147483647L * 2147483646L, new[] { 2147483647L, 2147483646L }.Lcm());
    }

    [Fact]
    public void LcmOverIntsAgreesWithTheStepByStepReferenceOnEveryEdgePairAndTriple()
    {
        foreach (int a in IntEdges)
        {
            foreach (int b in IntEdges)
            {
                Assert.Equal((int)ExpectedLcm(new BigInteger[] { a, b }, 32), new[] { a, b }.Lcm());
                foreach (int c in IntEdges)
                {
                    Assert.Equal((int)ExpectedLcm(new BigInteger[] { a, b, c }, 32), new[] { a, b, c }.Lcm());
                }
            }
        }
    }

    [Fact]
    public void LcmOverLongsAgreesWithTheStepByStepReferenceOnEveryEdgePairAndTriple()
    {
        foreach (long a in LongEdges)
        {
            foreach (long b in LongEdges)
            {
                Assert.Equal((long)ExpectedLcm(new BigInteger[] { a, b }, 64), new[] { a, b }.Lcm());
                foreach (long c in LongEdges)
                {
                    Assert.Equal((long)ExpectedLcm(new BigInteger[] { a, b, c }, 64), new[] { a, b, c }.Lcm());
                }
            }
        }
    }

    [Fact]
    public void LcmOverSmallSequencesAgreesWithTheReference()
    {
        foreach (int[] values in SmallSequences)
        {
            Assert.Equal((int)ExpectedLcm(values.Select(v => (BigInteger)v), 32), values.Lcm());
            Assert.Equal((long)ExpectedLcm(values.Select(v => (BigInteger)v), 64), values.Select(v => (long)v).Lcm());
        }
    }

    [Fact]
    public void LcmWrapsWithoutThrowingWhenTheResultLeavesTheType()
    {
        // 3 * 715827883 = 2147483649, which wraps to -2147483647; the sign rule then applies.
        Assert.Equal(2147483647, new[] { 3, 715827883 }.Lcm());
    }

    [Fact]
    public void LcmWalksTheSourceOnceToTheEnd()
    {
        var source = Sources.Once(2, 3, 4);
        Assert.Equal(12, source.Lcm());
        Assert.Equal(1, source.Enumerations);
        Assert.Equal(3, source.Yielded);
    }

    // ------------------------------------------------------------ Saturating

    private static int ClampToInt(BigInteger v) => v > int.MaxValue ? int.MaxValue : v < int.MinValue ? int.MinValue : (int)v;
    private static long ClampToLong(BigInteger v) => v > long.MaxValue ? long.MaxValue : v < long.MinValue ? long.MinValue : (long)v;

    [Fact]
    public void SaturatingIntAddAndSubAgreeWithAClampOnEveryEdgePair()
    {
        foreach (int a in IntEdges)
        {
            foreach (int b in IntEdges)
            {
                Assert.Equal(ClampToInt((BigInteger)a + b), Saturating.SaturatingAdd(a, b));
                Assert.Equal(ClampToInt((BigInteger)a - b), Saturating.SaturatingSub(a, b));
            }
        }
    }

    [Fact]
    public void SaturatingLongAddAndSubAgreeWithAClampOnEveryEdgePair()
    {
        foreach (long a in LongEdges)
        {
            foreach (long b in LongEdges)
            {
                Assert.Equal(ClampToLong((BigInteger)a + b), Saturating.SaturatingAdd(a, b));
                Assert.Equal(ClampToLong((BigInteger)a - b), Saturating.SaturatingSub(a, b));
            }
        }
    }

    [Fact]
    public void SaturatingAgreesWithAClampOnRandomValues()
    {
        const int seed = 20261109;
        var random = new Random(seed);
        for (int i = 0; i < 20000; i++)
        {
            long la = random.NextInt64(long.MinValue, long.MaxValue);
            long lb = random.NextInt64(long.MinValue, long.MaxValue);
            int ia = (int)la;
            int ib = (int)lb;
            Assert.True(Saturating.SaturatingAdd(ia, ib) == ClampToInt((BigInteger)ia + ib), $"seed {seed}");
            Assert.True(Saturating.SaturatingSub(ia, ib) == ClampToInt((BigInteger)ia - ib), $"seed {seed}");
            Assert.True(Saturating.SaturatingAdd(la, lb) == ClampToLong((BigInteger)la + lb), $"seed {seed}");
            Assert.True(Saturating.SaturatingSub(la, lb) == ClampToLong((BigInteger)la - lb), $"seed {seed}");
        }
    }

    [Fact]
    public void TheBoundsAreTheArgumentTypesOwn()
    {
        Assert.Equal(int.MaxValue, Saturating.SaturatingAdd(int.MaxValue, 1));
        Assert.Equal(int.MinValue, Saturating.SaturatingSub(int.MinValue, 1));
        Assert.Equal(long.MaxValue, Saturating.SaturatingAdd(long.MaxValue, 1L));
        Assert.Equal(long.MinValue, Saturating.SaturatingSub(long.MinValue, 1L));
        Assert.Equal(long.MaxValue, Saturating.SaturatingSub(0L, long.MinValue));
        Assert.Equal(int.MaxValue, Saturating.SaturatingSub(0, int.MinValue));
        Assert.Equal(-1L, Saturating.SaturatingAdd(long.MaxValue, long.MinValue));
    }

    [Fact]
    public void SaturatingNeverThrowsInACheckedCaller()
    {
        foreach (long a in LongEdges)
        {
            foreach (long b in LongEdges)
            {
                checked
                {
                    Saturating.SaturatingAdd(a, b);
                    Saturating.SaturatingSub(a, b);
                }
            }
        }
    }

    // ------------------------------------------------------------ MinMax

    private sealed record Tagged(int Key, int Tag) : IComparable<Tagged>
    {
        public int CompareTo(Tagged? other) => Key.CompareTo(other!.Key);
    }

    [Fact]
    public void MinMaxGivesBothOverEveryElementType()
    {
        Assert.Equal((1, 5), new[] { 3, 1, 5, 2 }.MinMax());
        Assert.Equal((-1L, 9L), new[] { 9L, -1L }.MinMax());
        Assert.Equal(("a", "z"), new[] { "m", "a", "z" }.MinMax());
        Assert.Equal((0.5, 1.5), new[] { 1.5, 0.5 }.MinMax());
    }

    [Fact]
    public void MinMaxNamesItsTwoResults()
    {
        var result = new[] { 2, 1 }.MinMax();
        Assert.Equal(1, result.Min);
        Assert.Equal(2, result.Max);
    }

    [Fact]
    public void MinMaxOfOneElementIsThatElementTwice() =>
        Assert.Equal((7, 7), new[] { 7 }.MinMax());

    [Fact]
    public void MinMaxOfEverySmallArrayAgreesWithAScan()
    {
        foreach (int[] values in Sources.AllArrays(5, 0, 1, 2).Where(a => a.Length > 0))
        {
            int min = values[0];
            int max = values[0];
            foreach (int value in values)
            {
                min = value < min ? value : min;
                max = value > max ? value : max;
            }
            Assert.Equal((min, max), values.MinMax());
        }
    }

    [Fact]
    public void MinMaxKeepsTheFirstOfEqualElementsForEachAnswer()
    {
        Tagged[] values = [new(2, 0), new(1, 1), new(3, 2), new(1, 3), new(3, 4)];
        var (min, max) = values.MinMax();
        Assert.Equal(1, min.Tag);
        Assert.Equal(2, max.Tag);
    }

    [Fact]
    public void MinMaxWalksAOnceOnlySourceOnce()
    {
        var source = Sources.Once(2, 3, 1);
        Assert.Equal((1, 3), source.MinMax());
        Assert.Equal(1, source.Enumerations);
        Assert.Equal(1, source.Disposes);
    }

    [Fact]
    public void MinMaxOfNothingThrowsInvalidOperation()
    {
        Assert.Throws<InvalidOperationException>(() => Array.Empty<int>().MinMax());
        Assert.Throws<InvalidOperationException>(() => Enumerable.Empty<string>().MinMax());
    }

    [Fact]
    public void MinMaxOfANullSequenceThrowsArgumentNull() =>
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).MinMax());

    [Fact]
    public void MinMaxOrdersThroughCompareToSoNaNIsTheMinimumWhereverItStands()
    {
        Assert.Equal((double.NaN, 2.0), new[] { double.NaN, 1.0, 2.0 }.MinMax());
        Assert.Equal((double.NaN, 2.0), new[] { 1.0, double.NaN, 2.0 }.MinMax());
        Assert.Equal((double.NaN, 2.0), new[] { 1.0, 2.0, double.NaN }.MinMax());
        Assert.Equal((double.NaN, double.NaN), new[] { double.NaN, double.NaN }.MinMax());
        Assert.Equal((float.NaN, 1f), new[] { 1f, float.NaN }.MinMax());
    }

    // ------------------------------------------------------------ BitWidth

    private static int WidthByShifting(ulong value)
    {
        int width = 0;
        while (value != 0)
        {
            width++;
            value >>= 1;
        }
        return width;
    }

    private static IEnumerable<ulong> Unsigned64Edges()
    {
        yield return 0;
        yield return ulong.MaxValue;
        for (int shift = 0; shift < 64; shift++)
        {
            ulong power = 1UL << shift;
            yield return power;
            yield return power - 1;
            yield return power + 1;
        }
    }

    [Fact]
    public void BitWidthOfZeroIsZeroInAllFourTypes()
    {
        Assert.Equal(0, 0.BitWidth());
        Assert.Equal(0, 0u.BitWidth());
        Assert.Equal(0, 0L.BitWidth());
        Assert.Equal(0, 0UL.BitWidth());
    }

    [Fact]
    public void BitWidthOfTen()
    {
        Assert.Equal(4, 10.BitWidth());
        Assert.Equal(4, 10u.BitWidth());
        Assert.Equal(4, 10L.BitWidth());
        Assert.Equal(4, 10UL.BitWidth());
    }

    [Fact]
    public void BitWidthOfANegativeIsTheWidthOfTheType()
    {
        Assert.Equal(32, (-1).BitWidth());
        Assert.Equal(32, int.MinValue.BitWidth());
        Assert.Equal(32, (-5).BitWidth());
        Assert.Equal(64, (-1L).BitWidth());
        Assert.Equal(64, long.MinValue.BitWidth());
        Assert.Equal(64, ((long)int.MinValue).BitWidth());
    }

    [Fact]
    public void BitWidthAgreesWithShiftingAtEveryPowerOfTwoAndItsNeighbours()
    {
        foreach (ulong value in Unsigned64Edges())
        {
            int expected = WidthByShifting(value);
            Assert.Equal(expected, value.BitWidth());

            if (value <= uint.MaxValue)
            {
                Assert.Equal(expected, ((uint)value).BitWidth());
            }
            if (value <= int.MaxValue)
            {
                Assert.Equal(expected, ((int)value).BitWidth());
            }
            if (value <= long.MaxValue)
            {
                Assert.Equal(expected, ((long)value).BitWidth());
            }
        }

        Assert.Equal(31, int.MaxValue.BitWidth());
        Assert.Equal(32, uint.MaxValue.BitWidth());
        Assert.Equal(63, long.MaxValue.BitWidth());
        Assert.Equal(64, ulong.MaxValue.BitWidth());
    }
}
