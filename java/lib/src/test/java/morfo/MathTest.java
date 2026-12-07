package morfo;

import static morfo.TestSupport.Once;
import static morfo.TestSupport.boxed;
import static morfo.TestSupport.once;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.math.BigDecimal;
import java.math.BigInteger;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import java.util.NoSuchElementException;
import java.util.Random;
import morfo.math.Bits;
import morfo.math.Gcd;
import morfo.math.Lcm;
import morfo.math.MinMax;
import morfo.math.Modular;
import morfo.math.Saturating;
import morfo.math.Sum;
import org.junit.jupiter.api.Test;

/** Sum, Gcd, Lcm, MinMax, Modular, Saturating and Bits, every arm: docs/modules/math.md. */
class MathTest {

    private static final double NAN = Double.NaN;
    private static final double INF = Double.POSITIVE_INFINITY;
    private static final float FNAN = Float.NaN;
    private static final float FINF = Float.POSITIVE_INFINITY;

    private static final BigInteger LONG_MIN = BigInteger.valueOf(Long.MIN_VALUE);
    private static final BigInteger LONG_MAX = BigInteger.valueOf(Long.MAX_VALUE);

    private static BigDecimal exactSum(double... values) {
        BigDecimal total = BigDecimal.ZERO;
        for (double v : values) {
            total = total.add(new BigDecimal(v));
        }
        return total;
    }

    private static double once_rounded(BigDecimal exact) {
        return Double.parseDouble(exact.toString());
    }

    private static float once_rounded_float(BigDecimal exact) {
        return Float.parseFloat(exact.toString());
    }

    private static void sameBits(double want, double got, String what) {
        assertEquals(Double.doubleToLongBits(want), Double.doubleToLongBits(got), what + ": want " + want + ", got " + got);
    }

    private static void sameBits(float want, float got, String what) {
        assertEquals(Float.floatToIntBits(want), Float.floatToIntBits(got), what + ": want " + want + ", got " + got);
    }

    private static List<Double> boxedDoubles(double... v) {
        return Arrays.stream(v).boxed().toList();
    }

    private static List<Float> boxedFloats(float... v) {
        List<Float> out = new ArrayList<>();
        for (float x : v) {
            out.add(x);
        }
        return out;
    }

    private static void sumsTo(double want, double... v) {
        sameBits(want, Sum.ofDoubles(v), "array " + Arrays.toString(v));
        sameBits(want, Sum.ofDoubles(boxedDoubles(v)), "boxed " + Arrays.toString(v));
    }

    private static void sumsTo(float want, float... v) {
        sameBits(want, Sum.ofFloats(v), "array " + Arrays.toString(v));
        sameBits(want, Sum.ofFloats(boxedFloats(v)), "boxed " + Arrays.toString(v));
    }

    // -------------------------------------------------------------------- Sum

    @Test
    void sumEveryArmAddsAndIsZeroOnEmpty() {
        assertEquals(6, Sum.ofInts(new int[] {1, 2, 3}));
        assertEquals(6, Sum.ofInts(List.of(1, 2, 3)));
        assertEquals(6L, Sum.ofLongs(new long[] {1, 2, 3}));
        assertEquals(6L, Sum.ofLongs(List.of(1L, 2L, 3L)));
        assertEquals(6.0, Sum.ofDoubles(new double[] {1, 2, 3}));
        assertEquals(6.0, Sum.ofDoubles(List.of(1.0, 2.0, 3.0)));
        assertEquals(6f, Sum.ofFloats(new float[] {1, 2, 3}));
        assertEquals(6f, Sum.ofFloats(List.of(1f, 2f, 3f)));
        assertEquals(0, Sum.ofInts(new int[0]));
        assertEquals(0, Sum.ofInts(List.of()));
        assertEquals(0L, Sum.ofLongs(new long[0]));
        assertEquals(0L, Sum.ofLongs(List.of()));
        assertEquals(0.0, Sum.ofDoubles(new double[0]));
        assertEquals(0.0, Sum.ofDoubles(List.of()));
        assertEquals(0f, Sum.ofFloats(new float[0]));
        assertEquals(0f, Sum.ofFloats(List.of()));
    }

    @Test
    void sumIntegersWrapAtTheLimits() {
        assertEquals(Integer.MIN_VALUE, Sum.ofInts(new int[] {Integer.MAX_VALUE, 1}));
        assertEquals(Integer.MAX_VALUE, Sum.ofInts(new int[] {Integer.MIN_VALUE, -1}));
        assertEquals(-2, Sum.ofInts(new int[] {Integer.MAX_VALUE, Integer.MAX_VALUE}));
        assertEquals(Integer.MIN_VALUE, Sum.ofInts(List.of(Integer.MAX_VALUE, 1)));
        assertEquals(Integer.MAX_VALUE, Sum.ofInts(List.of(Integer.MIN_VALUE, -1)));
        assertEquals(Long.MIN_VALUE, Sum.ofLongs(new long[] {Long.MAX_VALUE, 1}));
        assertEquals(Long.MAX_VALUE, Sum.ofLongs(new long[] {Long.MIN_VALUE, -1}));
        assertEquals(Long.MIN_VALUE, Sum.ofLongs(List.of(Long.MAX_VALUE, 1L)));
        assertEquals(-2L, Sum.ofLongs(List.of(Long.MAX_VALUE, Long.MAX_VALUE)));
    }

    @Test
    void sumWalksAOnceOnlySource() {
        assertEquals(3, Sum.ofInts(once(1, 2)));
        assertEquals(3L, Sum.ofLongs(once(1L, 2L)));
        assertEquals(3.0, Sum.ofDoubles(once(1.0, 2.0)));
        assertEquals(3f, Sum.ofFloats(once(1f, 2f)));
    }

    @Test
    void sumOfDoublesIsTheTrueSumRoundedOnce() {
        sumsTo(0.6, 0.1, 0.2, 0.3);
        sumsTo(1.0, 1e100, 1.0, -1e100);
        sumsTo(2.0, 1.0, 1e100, 1.0, -1e100);
        // 1 + 2^-53 is halfway, and rounds to even.
        sumsTo(1.0, 1.0, 0x1p-53);
        // A hair above halfway rounds up, however small the hair.
        sumsTo(Math.nextUp(1.0), 1.0, 0x1p-53, 0x1p-200);
        // A hair below halfway stays.
        sumsTo(1.0, 1.0, 0x1p-53, -0x1p-200);
        // Below 1 + 2^-52 sits on an odd mantissa, so halfway rounds up.
        sumsTo(1.0 + 0x1p-51, 1.0 + 0x1p-52, 0x1p-53);
        sumsTo(-1.0, -1.0, -0x1p-53);
        sumsTo(Math.nextDown(-1.0), -1.0, -0x1p-53, -0x1p-200);
    }

    @Test
    void sumOfDoublesMatchesAnExactReferenceSeeded() {
        long seed = 0x5EED3L;
        Random random = new Random(seed);
        for (int round = 0; round < 500; round++) {
            int n = 1 + random.nextInt(40);
            double[] v = new double[n];
            for (int i = 0; i < n; i++) {
                int exponent = random.nextInt(2000) - 1000;
                v[i] = (random.nextBoolean() ? 1 : -1) * Math.scalb(1 + random.nextDouble(), exponent);
            }
            sumsTo(once_rounded(exactSum(v)), v);
        }
    }

    @Test
    void sumOfDoublesDoesNotDependOnOrder() {
        long seed = 0x5EED4L;
        Random random = new Random(seed);
        List<Double> values = new ArrayList<>();
        for (int i = 0; i < 200; i++) {
            values.add(Math.scalb(random.nextDouble() - 0.5, random.nextInt(600) - 300));
        }
        double[] asArray = values.stream().mapToDouble(Double::doubleValue).toArray();
        double want = once_rounded(exactSum(asArray));
        for (int round = 0; round < 20; round++) {
            Collections.shuffle(values, random);
            sameBits(want, Sum.ofDoubles(values), "seed " + seed);
        }
    }

    @Test
    void sumOfDoublesGrowsItsPartialsPastTheFirstCapacity() {
        // 2^k at every 50th exponent gives 42 partials that do not overlap.
        double[] v = new double[42];
        for (int i = 0; i < v.length; i++) {
            v[i] = Math.scalb(1.0, 1000 - i * 50);
        }
        sumsTo(once_rounded(exactSum(v)), v);
        sameBits(0.0, Sum.ofDoubles(new double[] {v[0], v[1], v[41], -v[0], -v[1], -v[41]}), "cancels");
    }

    @Test
    void sumOfDoublesSubnormals() {
        sumsTo(2 * Double.MIN_VALUE, Double.MIN_VALUE, Double.MIN_VALUE);
        sumsTo(Double.MIN_NORMAL, Double.MIN_NORMAL - Double.MIN_VALUE, Double.MIN_VALUE);
    }

    @Test
    void sumOfDoublesPlainLoopAnswersForInfinityAndNan() {
        sumsTo(INF, INF, 1.0);
        sumsTo(INF, 1.0, INF, 2.0);
        sumsTo(-INF, -INF, 1.0);
        sumsTo(NAN, INF, -INF);
        sumsTo(NAN, -INF, 1.0, INF);
        sumsTo(NAN, NAN, 1.0);
        sumsTo(NAN, 1.0, NAN);
        sumsTo(NAN, NAN, INF);
        sumsTo(NAN, INF, NAN);
    }

    @Test
    void sumOfDoublesPastTheRangeStaysInfinite() {
        sumsTo(INF, Double.MAX_VALUE, Double.MAX_VALUE);
        sumsTo(-INF, -Double.MAX_VALUE, -Double.MAX_VALUE);
        sumsTo(INF, Double.MAX_VALUE, Double.MAX_VALUE, -Double.MAX_VALUE);
        sumsTo(Double.MAX_VALUE, Double.MAX_VALUE, 1.0);
    }

    @Test
    void sumOfFloatsIsTheTrueSumRoundedOnce() {
        sumsTo(0.6f, 0.1f, 0.2f, 0.3f, -0.1f + 0.1f);
        float tie = 0x1p-24f;
        float hair = 0x1p-80f;
        float odd = Math.nextUp(1f);
        sumsTo(1f, 1f, tie);
        sumsTo(Math.nextUp(1f), 1f, tie, hair);
        sumsTo(1f, 1f, tie, -hair);
        sumsTo(Math.nextUp(odd), odd, tie);
        sumsTo(odd, odd, tie, -hair);
        sumsTo(-1f, -1f, -tie);
        sumsTo(Math.nextDown(-1f), -1f, -tie, -hair);
    }

    /**
     * The fold runs in double, so the double it ends on is rounded a second time. These totals
     * sit one double step from the midpoint of two floats, where a step taken toward what was
     * left below lands on the midpoint and the second rounding goes the wrong way.
     */
    @Test
    void sumOfFloatsBesideTheMidpointOfTwoFloats() {
        float next = 0x1.000002p0f; // the float after 1
        float after = 0x1.000004p0f; // and the one after that
        float half = 0x1p-24f; // half the distance between them
        sumsTo(next, next, half, -0x1p-52f, 0x1p-60f);
        sumsTo(next, 1f, half, 0x1p-52f, -0x1p-60f);
        sumsTo(-next, -next, -half, 0x1p-52f, -0x1p-60f);
        sumsTo(-next, -1f, -half, -0x1p-52f, 0x1p-60f);
        sumsTo(next, 1f, half, 0x1p-60f);
        sumsTo(next, next, half, -0x1p-60f);
        // The midpoints themselves go to even.
        sumsTo(1f, 1f, half);
        sumsTo(after, next, half);
    }

    @Test
    void sumOfFloatsMatchesAnExactReferenceSeeded() {
        long seed = 0x5EED5L;
        Random random = new Random(seed);
        for (int round = 0; round < 500; round++) {
            int n = 1 + random.nextInt(20);
            float[] v = new float[n];
            double[] exact = new double[n];
            for (int i = 0; i < n; i++) {
                int exponent = random.nextInt(60) - 30;
                v[i] = (random.nextBoolean() ? 1 : -1) * Math.scalb(1 + random.nextFloat(), exponent);
                exact[i] = v[i];
            }
            sumsTo(once_rounded_float(exactSum(exact)), v);
        }
    }

    @Test
    void sumOfFloatsPlainLoopAnswersForInfinityAndNan() {
        sumsTo(FINF, FINF, 1f);
        sumsTo(-FINF, -FINF, 1f);
        sumsTo(FNAN, FINF, -FINF);
        sumsTo(FNAN, FNAN, 1f);
        sumsTo(FNAN, 1f, FNAN);
        sumsTo(FINF, Float.MAX_VALUE, Float.MAX_VALUE);
        sumsTo(-FINF, -Float.MAX_VALUE, -Float.MAX_VALUE);
    }

    // ---------------------------------------------------------------- Gcd, Lcm

    @Test
    void gcdEveryArmAndTheEmptyIdentity() {
        assertEquals(6, Gcd.ofInts(new int[] {12, 18}));
        assertEquals(6, Gcd.ofInts(List.of(12, 18)));
        assertEquals(6L, Gcd.ofLongs(new long[] {12, 18}));
        assertEquals(6L, Gcd.ofLongs(List.of(12L, 18L)));
        assertEquals(0, Gcd.ofInts(new int[0]));
        assertEquals(0, Gcd.ofInts(List.of()));
        assertEquals(0L, Gcd.ofLongs(new long[0]));
        assertEquals(0L, Gcd.ofLongs(List.of()));
    }

    @Test
    void gcdZeroAndSign() {
        assertEquals(5, Gcd.ofInts(new int[] {0, 5}));
        assertEquals(5, Gcd.ofInts(new int[] {5, 0}));
        assertEquals(0, Gcd.ofInts(new int[] {0, 0}));
        assertEquals(2, Gcd.ofInts(new int[] {-4, 6}));
        assertEquals(2, Gcd.ofInts(new int[] {4, -6}));
        assertEquals(2, Gcd.ofInts(new int[] {-4, -6}));
        assertEquals(7, Gcd.ofInts(new int[] {-7}));
        assertEquals(2L, Gcd.ofLongs(new long[] {-4, 6}));
        assertEquals(2, Gcd.ofInts(List.of(-4, 6)));
        assertEquals(2L, Gcd.ofLongs(List.of(4L, -6L)));
    }

    @Test
    void gcdOfTheSignedMinimumKeepsItsValueAndOtherwiseDivides() {
        int min = Integer.MIN_VALUE;
        assertEquals(min, Gcd.ofInts(new int[] {min}));
        assertEquals(min, Gcd.ofInts(new int[] {min, min}));
        assertEquals(min, Gcd.ofInts(new int[] {min, 0}));
        assertEquals(min, Gcd.ofInts(new int[] {0, min}));
        assertEquals(1, Gcd.ofInts(new int[] {min, -1}));
        assertEquals(1, Gcd.ofInts(new int[] {-1, min}));
        assertEquals(2, Gcd.ofInts(new int[] {min, 6}));
        assertEquals(1, Gcd.ofInts(new int[] {min, Integer.MAX_VALUE}));
        assertEquals(min, Gcd.ofInts(List.of(min)));
        assertEquals(1, Gcd.ofInts(List.of(min, -1)));
        long lmin = Long.MIN_VALUE;
        assertEquals(lmin, Gcd.ofLongs(new long[] {lmin}));
        assertEquals(lmin, Gcd.ofLongs(new long[] {lmin, lmin}));
        assertEquals(lmin, Gcd.ofLongs(new long[] {lmin, 0}));
        assertEquals(1L, Gcd.ofLongs(new long[] {lmin, -1}));
        assertEquals(2L, Gcd.ofLongs(new long[] {lmin, 6}));
        assertEquals(1L, Gcd.ofLongs(new long[] {lmin, Long.MAX_VALUE}));
        assertEquals(lmin, Gcd.ofLongs(List.of(lmin)));
        assertEquals(1L, Gcd.ofLongs(List.of(lmin, -1L)));
    }

    @Test
    void gcdAndLcmMatchBigIntegerSeeded() {
        long seed = 0x5EED6L;
        Random random = new Random(seed);
        for (int round = 0; round < 2000; round++) {
            int n = 1 + random.nextInt(5);
            long[] v = new long[n];
            BigInteger gcd = BigInteger.ZERO;
            BigInteger lcm = BigInteger.ONE;
            for (int i = 0; i < n; i++) {
                v[i] = (random.nextBoolean() ? 1 : -1) * (long) (random.nextInt(3000) + 1) * (random.nextBoolean() ? 1 : 6);
                BigInteger b = BigInteger.valueOf(v[i]).abs();
                gcd = gcd.gcd(b);
                lcm = lcm.multiply(b).divide(lcm.gcd(b));
            }
            String at = "seed " + seed + " round " + round + " " + Arrays.toString(v);
            assertEquals(gcd.longValue(), Gcd.ofLongs(v), at);
            if (lcm.bitLength() < 63) {
                assertEquals(lcm.longValue(), Lcm.ofLongs(v), at);
            }
            int[] ints = Arrays.stream(v).mapToInt(x -> (int) x).toArray();
            assertEquals(gcd.longValue(), Gcd.ofInts(ints), at);
            if (lcm.bitLength() < 31) {
                assertEquals(lcm.intValue(), Lcm.ofInts(ints), at);
            }
        }
    }

    @Test
    void gcdStopsAtTheFirstOneOverAnIterable() {
        Once<Integer> ints = once(4, 6, 3, 999);
        assertEquals(1, Gcd.ofInts(ints));
        assertEquals(3, ints.consumed, "gcd(4, 6, 3) is already 1");
        Once<Long> longs = once(5L, 7L, 999L);
        assertEquals(1L, Gcd.ofLongs(longs));
        assertEquals(2, longs.consumed);
        Once<Integer> never = once(8, 12);
        assertEquals(4, Gcd.ofInts(never));
        assertEquals(2, never.consumed, "walked to the end when nothing settles it");
    }

    @Test
    void lcmEveryArmAndTheEmptyIdentity() {
        assertEquals(36, Lcm.ofInts(new int[] {12, 18}));
        assertEquals(36, Lcm.ofInts(List.of(12, 18)));
        assertEquals(36L, Lcm.ofLongs(new long[] {12, 18}));
        assertEquals(36L, Lcm.ofLongs(List.of(12L, 18L)));
        assertEquals(1, Lcm.ofInts(new int[0]));
        assertEquals(1, Lcm.ofInts(List.of()));
        assertEquals(1L, Lcm.ofLongs(new long[0]));
        assertEquals(1L, Lcm.ofLongs(List.of()));
    }

    @Test
    void lcmZeroAndSign() {
        assertEquals(0, Lcm.ofInts(new int[] {3, 0, 5}));
        assertEquals(0, Lcm.ofInts(new int[] {0}));
        assertEquals(0L, Lcm.ofLongs(new long[] {3, 0}));
        assertEquals(12, Lcm.ofInts(new int[] {-4, 6}));
        assertEquals(12, Lcm.ofInts(new int[] {4, -6}));
        assertEquals(12, Lcm.ofInts(new int[] {-4, -6}));
        assertEquals(5, Lcm.ofInts(new int[] {-5}));
        assertEquals(12, Lcm.ofInts(List.of(-4, 6)));
        assertEquals(12L, Lcm.ofLongs(List.of(4L, -6L)));
    }

    @Test
    void lcmStopsAtTheFirstZeroOverAnIterable() {
        Once<Integer> ints = once(4, 0, 7, 999);
        assertEquals(0, Lcm.ofInts(ints));
        assertEquals(2, ints.consumed);
        Once<Long> longs = once(0L, 7L);
        assertEquals(0L, Lcm.ofLongs(longs));
        assertEquals(1, longs.consumed);
    }

    @Test
    void lcmDividesBeforeItMultiplies() {
        assertEquals(1 << 30, Lcm.ofInts(new int[] {1 << 30, 1 << 29}), "a * b would not fit");
        assertEquals(1L << 62, Lcm.ofLongs(new long[] {1L << 62, 1L << 61}));
        assertEquals(Integer.MAX_VALUE, Lcm.ofInts(new int[] {Integer.MAX_VALUE, Integer.MAX_VALUE}));
        assertEquals(Long.MAX_VALUE, Lcm.ofLongs(new long[] {Long.MAX_VALUE, Long.MAX_VALUE}));
    }

    @Test
    void lcmOutsideTheTypeWrapsAndStaysNonNegative() {
        // 65537 and 65539 are primes; 4295229443 wraps to 262147.
        assertEquals(262147, Lcm.ofInts(new int[] {65537, 65539}));
        assertEquals(262147, Lcm.ofInts(List.of(65537, 65539)));
        // 3 * 715827883 = 2147483649 wraps to -2147483647, and the sign rule takes the absolute.
        assertEquals(2147483647, Lcm.ofInts(new int[] {3, 715827883}));
        // 2^32 + 1 is 641 * 6700417 and wraps to 1 in 32 bits.
        assertEquals(1, Lcm.ofInts(new int[] {641, 6700417}));
        // 3037000507 and 3037000537 are primes; the product passes 2^63.
        long a = 3037000507L;
        long b = 3037000537L;
        long wrapped = BigInteger.valueOf(a).multiply(BigInteger.valueOf(b)).longValue();
        assertEquals(Math.abs(wrapped), Lcm.ofLongs(new long[] {a, b}));
    }

    @Test
    void lcmOfTheSignedMinimumKeepsItsValue() {
        assertEquals(Integer.MIN_VALUE, Lcm.ofInts(new int[] {Integer.MIN_VALUE}));
        assertEquals(Long.MIN_VALUE, Lcm.ofLongs(new long[] {Long.MIN_VALUE}));
    }

    // ----------------------------------------------------------------- MinMax

    @Test
    void minMaxEveryArm() {
        assertEquals(new MinMax.IntPair(1, 3), MinMax.of(new int[] {2, 1, 3}));
        assertEquals(new MinMax.LongPair(1, 3), MinMax.of(new long[] {2, 1, 3}));
        assertEquals(new MinMax.DoublePair(1, 3), MinMax.of(new double[] {2, 1, 3}));
        assertEquals(new MinMax.Pair<>(1, 3), MinMax.of(List.of(2, 1, 3)));
        assertEquals(new MinMax.Pair<>("a", "c"), MinMax.of(List.of("b", "a", "c")));
    }

    @Test
    void minMaxOneElementIsBoth() {
        assertEquals(new MinMax.IntPair(5, 5), MinMax.of(new int[] {5}));
        assertEquals(new MinMax.LongPair(5, 5), MinMax.of(new long[] {5}));
        assertEquals(new MinMax.DoublePair(5, 5), MinMax.of(new double[] {5}));
        assertEquals(new MinMax.Pair<>(5, 5), MinMax.of(List.of(5)));
    }

    @Test
    void minMaxEmptyRaises() {
        assertThrows(NoSuchElementException.class, () -> MinMax.of(new int[0]));
        assertThrows(NoSuchElementException.class, () -> MinMax.of(new long[0]));
        assertThrows(NoSuchElementException.class, () -> MinMax.of(new double[0]));
        assertThrows(NoSuchElementException.class, () -> MinMax.of(List.<Integer>of()));
    }

    @Test
    void minMaxAtTheLimits() {
        assertEquals(new MinMax.IntPair(Integer.MIN_VALUE, Integer.MAX_VALUE),
                MinMax.of(new int[] {Integer.MAX_VALUE, Integer.MIN_VALUE}));
        assertEquals(new MinMax.LongPair(Long.MIN_VALUE, Long.MAX_VALUE),
                MinMax.of(new long[] {Long.MAX_VALUE, Long.MIN_VALUE}));
    }

    @Test
    void minMaxTiesKeepTheFirstOfEach() {
        record Key(int k, String tag) implements Comparable<Key> {
            @Override
            public int compareTo(Key o) {
                return Integer.compare(k, o.k);
            }
        }
        Key low1 = new Key(1, "low1");
        Key low2 = new Key(1, "low2");
        Key high1 = new Key(9, "high1");
        Key high2 = new Key(9, "high2");
        Key mid = new Key(5, "mid");
        MinMax.Pair<Key> p = MinMax.of(List.of(mid, high1, low1, high2, low2));
        assertSame(low1, p.min());
        assertSame(high1, p.max());
    }

    @Test
    void minMaxNanIsTheLargestWhereverItStands() {
        for (double[] v : new double[][] {{NAN, 1.0, 3.0}, {1.0, NAN, 3.0}, {1.0, 3.0, NAN}}) {
            MinMax.DoublePair p = MinMax.of(v);
            assertEquals(1.0, p.min(), Arrays.toString(v));
            assertTrue(Double.isNaN(p.max()), Arrays.toString(v));
        }
        MinMax.DoublePair above = MinMax.of(new double[] {Double.POSITIVE_INFINITY, NAN, -1.0});
        assertEquals(-1.0, above.min());
        assertTrue(Double.isNaN(above.max()));
        MinMax.DoublePair only = MinMax.of(new double[] {NAN, NAN});
        assertTrue(Double.isNaN(only.min()));
        assertTrue(Double.isNaN(only.max()));
    }

    @Test
    void minMaxSignedZeroIsOrderedAsArraysSortOrdersIt() {
        for (double[] v : new double[][] {{-0.0, 0.0}, {0.0, -0.0}}) {
            MinMax.DoublePair p = MinMax.of(v);
            sameBits(-0.0, p.min(), "min of " + Arrays.toString(v));
            sameBits(0.0, p.max(), "max of " + Arrays.toString(v));
        }
    }

    @Test
    void minMaxOfDoublesIsOneAnswerInBothArmsAndTheEndsOfASort() {
        double[] pool = {NAN, -0.0, 0.0, 1.0, -1.0, 2.5,
                Double.POSITIVE_INFINITY, Double.NEGATIVE_INFINITY};
        Random random = new Random(4003);
        for (int round = 0; round < 2000; round++) {
            double[] v = new double[1 + random.nextInt(6)];
            for (int i = 0; i < v.length; i++) {
                v[i] = pool[random.nextInt(pool.length)];
            }
            double[] sorted = v.clone();
            Arrays.sort(sorted);
            double smallest = sorted[0];
            double largest = sorted[sorted.length - 1];
            String what = Arrays.toString(v);
            MinMax.DoublePair primitive = MinMax.of(v);
            sameBits(smallest, primitive.min(), "double[] min of " + what);
            sameBits(largest, primitive.max(), "double[] max of " + what);
            MinMax.Pair<Double> boxedPair = MinMax.of(Arrays.stream(v).boxed().toList());
            sameBits(smallest, boxedPair.min(), "List<Double> min of " + what);
            sameBits(largest, boxedPair.max(), "List<Double> max of " + what);
        }
    }

    @Test
    void minMaxOnePassOverAOnceOnlySourceAndNoWrites() {
        assertEquals(new MinMax.Pair<>(1, 3), MinMax.of(once(2, 1, 3)));
        int[] v = {2, 1, 3};
        MinMax.of(v);
        assertEquals(List.of(2, 1, 3), boxed(v));
    }

    @Test
    void minMaxRecordsAreValues() {
        var ints = new MinMax.IntPair(1, 2);
        assertEquals(1, ints.min());
        assertEquals(2, ints.max());
        var longs = new MinMax.LongPair(1, 2);
        assertEquals(1L, longs.min());
        assertEquals(2L, longs.max());
        var doubles = new MinMax.DoublePair(1, 2);
        assertEquals(1.0, doubles.min());
        assertEquals(2.0, doubles.max());
        var objects = new MinMax.Pair<>("a", "b");
        assertEquals("a", objects.min());
        assertEquals("b", objects.max());
        assertEquals(new MinMax.IntPair(1, 2).hashCode(), ints.hashCode());
    }

    // ---------------------------------------------------------------- Modular

    private static long modPowBig(long base, long exp, long mod) {
        return BigInteger.valueOf(base).modPow(BigInteger.valueOf(exp), BigInteger.valueOf(mod)).longValue();
    }

    @Test
    void powBothArms() {
        assertEquals(1024, Modular.pow(2, 10, 2000));
        assertEquals(1024L, Modular.pow(2L, 10L, 2000L));
        assertEquals(24, Modular.pow(2, 10, 1000));
        assertEquals(2, Modular.pow(-2, 3, 5), "reduced first");
        assertEquals(2L, Modular.pow(-2L, 3L, 5L));
        assertEquals(0, Modular.pow(5, 3, 5));
    }

    @Test
    void powZeroExponentAndModulusOne() {
        assertEquals(1, Modular.pow(0, 0, 7));
        assertEquals(1L, Modular.pow(0L, 0L, 7L));
        assertEquals(1, Modular.pow(9, 0, 7));
        assertEquals(0, Modular.pow(9, 0, 1), "1 % 1");
        assertEquals(0L, Modular.pow(9L, 0L, 1L));
        assertEquals(0, Modular.pow(9, 100, 1));
        assertEquals(0L, Modular.pow(-9L, Long.MAX_VALUE, 1L));
    }

    @Test
    void powRejectsBadPreconditions() {
        for (int mod : new int[] {0, -1, Integer.MIN_VALUE}) {
            assertThrows(IllegalArgumentException.class, () -> Modular.pow(2, 3, mod));
            assertThrows(IllegalArgumentException.class, () -> Modular.pow(2L, 3L, (long) mod));
        }
        assertThrows(IllegalArgumentException.class, () -> Modular.pow(2L, 3L, Long.MIN_VALUE));
        for (int exp : new int[] {-1, Integer.MIN_VALUE}) {
            assertThrows(IllegalArgumentException.class, () -> Modular.pow(2, exp, 5));
            assertThrows(IllegalArgumentException.class, () -> Modular.pow(2L, (long) exp, 5L));
        }
        assertThrows(IllegalArgumentException.class, () -> Modular.pow(2L, Long.MIN_VALUE, 5L));
    }

    @Test
    void powNearLongMaxValueDoesNotOverflow() {
        long max = Long.MAX_VALUE; // 2^63 - 1
        assertEquals(1L, Modular.pow(max - 1, 2L, max), "(-1)^2");
        assertEquals(max - 1, Modular.pow(max - 1, 3L, max), "(-1)^3");
        assertEquals(max - 1, Modular.pow(max - 1, max, max), "(-1)^odd");
        assertEquals(1L, Modular.pow(max - 1, max - 1, max), "(-1)^even");
        assertEquals(0L, Modular.pow(max, 5L, max), "0^5");
        assertEquals(max - 1, Modular.pow(-1L, 1L, max), "reduced into the range");
        assertEquals(modPowBig(3, max, max), Modular.pow(3L, max, max));
        assertEquals(modPowBig(max - 2, max - 2, max - 1), Modular.pow(max - 2, max - 2, max - 1));
        // Long.MIN_VALUE as the base: 2^63 is 1 modulo 2^63 - 1, so its residue is -1 there.
        assertEquals(max - 1, Modular.pow(Long.MIN_VALUE, 1L, max));
        assertEquals(1L, Modular.pow(Long.MIN_VALUE, 2L, max));
    }

    @Test
    void powIntArmNearIntegerMaxValue() {
        int max = Integer.MAX_VALUE;
        assertEquals(1, Modular.pow(max - 1, 2, max));
        assertEquals(max - 1, Modular.pow(max - 1, max, max));
        assertEquals(max - 1, Modular.pow(Integer.MIN_VALUE, 1, max));
        assertEquals((int) modPowBig(3, max, max), Modular.pow(3, max, max));
    }

    @Test
    void powMatchesBigIntegerSeeded() {
        long seed = 0x5EED7L;
        Random random = new Random(seed);
        for (int round = 0; round < 4000; round++) {
            int bits = 1 + random.nextInt(63);
            long mod = Math.max(1L, random.nextLong() >>> (64 - bits));
            long base = random.nextLong();
            long exp = random.nextLong() >>> (1 + random.nextInt(63));
            String at = "seed " + seed + " round " + round + " base=" + base + " exp=" + exp + " mod=" + mod;
            long got = Modular.pow(base, exp, mod);
            assertEquals(modPowBig(base, exp, mod), got, at);
            assertTrue(got >= 0 && got < mod, at);
        }
        for (int round = 0; round < 2000; round++) {
            int mod = Math.max(1, random.nextInt() >>> (1 + random.nextInt(31)));
            int base = random.nextInt();
            int exp = random.nextInt() >>> (1 + random.nextInt(31));
            int got = Modular.pow(base, exp, mod);
            String at = "seed " + seed + " round " + round + " base=" + base + " exp=" + exp + " mod=" + mod;
            assertEquals(modPowBig(base, exp, mod), (long) got, at);
            assertTrue(got >= 0 && got < mod, at);
        }
    }

    @Test
    void powDividesAProductOfTwoWordsByItsModulus() {
        // Past 63 bits a product is divided by the modulus as a 128-bit number. The moduli
        // are the ones a long division has to correct its estimate for: a top digit that is
        // all ones or a lone bit, and the largest residue on both sides.
        long[] moduli = {
            Long.MAX_VALUE, Long.MAX_VALUE - 24, (1L << 62) - 57, (1L << 62) + 1, 1L << 62,
            (1L << 32) + 15, (1L << 33) - 9, 4294967296L, 4294967295L, 3037000500L,
            0x7FFF_FFFF_0000_0001L, 0x4000_0000_FFFF_FFFFL, 0x0000_0001_FFFF_FFFFL, (1L << 40) + 1,
        };
        long seed = 0xD1D1DEL;
        Random random = new Random(seed);
        for (int round = 0; round < 20_000; round++) {
            long mod = round % 2 == 0
                ? moduli[round / 2 % moduli.length]
                : Math.max(1L, random.nextLong() >>> (1 + random.nextInt(32)));
            long base = round % 5 == 0 ? mod - 1 : random.nextLong();
            long exp = round % 7 == 0 ? 2 : 1 + (random.nextLong() >>> (40 + random.nextInt(23)));
            String at = "seed " + seed + " round " + round + " base=" + base + " exp=" + exp + " mod=" + mod;
            assertEquals(modPowBig(base, exp, mod), Modular.pow(base, exp, mod), at);
        }
    }

    @Test
    void powWithTheLargestExponentFinishesWithoutLooping() {
        // The cost row: O(log exp) squarings. A linear loop would not finish this test.
        assertEquals(modPowBig(2, Long.MAX_VALUE, 1_000_000_007L), Modular.pow(2L, Long.MAX_VALUE, 1_000_000_007L));
    }

    // ------------------------------------------------------------- Saturating

    private static final int[] INT_EDGES = {
        Integer.MIN_VALUE, Integer.MIN_VALUE + 1, Integer.MIN_VALUE / 2, -1, 0, 1, Integer.MAX_VALUE / 2, Integer.MAX_VALUE - 1, Integer.MAX_VALUE,
    };
    private static final long[] LONG_EDGES = {
        Long.MIN_VALUE, Long.MIN_VALUE + 1, Long.MIN_VALUE / 2, -1, 0, 1, Long.MAX_VALUE / 2, Long.MAX_VALUE - 1, Long.MAX_VALUE,
    };

    private static long clampInt(long v) {
        return v > Integer.MAX_VALUE ? Integer.MAX_VALUE : v < Integer.MIN_VALUE ? Integer.MIN_VALUE : v;
    }

    private static long clampLong(BigInteger v) {
        return v.compareTo(LONG_MAX) > 0 ? Long.MAX_VALUE : v.compareTo(LONG_MIN) < 0 ? Long.MIN_VALUE : v.longValue();
    }

    @Test
    void saturatingIntOverEveryPairOfEdges() {
        for (int a : INT_EDGES) {
            for (int b : INT_EDGES) {
                assertEquals(clampInt((long) a + b), (long) Saturating.add(a, b), a + " + " + b);
                assertEquals(clampInt((long) a - b), (long) Saturating.sub(a, b), a + " - " + b);
            }
        }
    }

    @Test
    void saturatingLongOverEveryPairOfEdges() {
        for (long a : LONG_EDGES) {
            for (long b : LONG_EDGES) {
                BigInteger x = BigInteger.valueOf(a);
                BigInteger y = BigInteger.valueOf(b);
                assertEquals(clampLong(x.add(y)), Saturating.add(a, b), a + " + " + b);
                assertEquals(clampLong(x.subtract(y)), Saturating.sub(a, b), a + " - " + b);
            }
        }
    }

    @Test
    void saturatingNamedCases() {
        assertEquals(Integer.MAX_VALUE, Saturating.add(Integer.MAX_VALUE, 1));
        assertEquals(Integer.MIN_VALUE, Saturating.add(Integer.MIN_VALUE, -1));
        assertEquals(Integer.MAX_VALUE, Saturating.sub(0, Integer.MIN_VALUE));
        assertEquals(Long.MAX_VALUE, Saturating.sub(0L, Long.MIN_VALUE));
        assertEquals(Long.MIN_VALUE, Saturating.sub(-2L, Long.MAX_VALUE));
    }

    // ------------------------------------------------------------------- Bits

    @Test
    void bitsWidthIntAndLong() {
        assertEquals(0, Bits.width(0));
        assertEquals(0, Bits.width(0L));
        assertEquals(1, Bits.width(1));
        assertEquals(4, Bits.width(10));
        assertEquals(31, Bits.width(Integer.MAX_VALUE));
        assertEquals(63, Bits.width(Long.MAX_VALUE));
        assertEquals(32, Bits.width(-1));
        assertEquals(32, Bits.width(Integer.MIN_VALUE));
        assertEquals(64, Bits.width(-1L));
        assertEquals(64, Bits.width(Long.MIN_VALUE));
    }

    @Test
    void bitsWidthAgainstBigIntegerAtEveryPowerOfTwo() {
        for (int shift = 0; shift < 31; shift++) {
            for (int delta = -1; delta <= 1; delta++) {
                int v = (1 << shift) + delta;
                if (v >= 0) {
                    assertEquals(BigInteger.valueOf(v).bitLength(), Bits.width(v), "v=" + v);
                }
            }
        }
        for (int shift = 0; shift < 63; shift++) {
            for (int delta = -1; delta <= 1; delta++) {
                long v = (1L << shift) + delta;
                if (v >= 0) {
                    assertEquals(BigInteger.valueOf(v).bitLength(), Bits.width(v), "v=" + v);
                }
            }
        }
    }

    @Test
    void bitsWidthPicksTheArmByTheArgumentsType() {
        byte b = -1;
        short s = -1;
        assertEquals(32, Bits.width(b), "byte widens to int");
        assertEquals(32, Bits.width(s), "short widens to int");
        assertEquals(64, Bits.width((long) -1));
    }
}
