package morfo.math;

import java.util.Arrays;

/**
 * Left folds over already-materialized collections of numbers. Reads no
 * input of its own — compose it with {@code morfo.io.Reader}. See
 * docs/modules/math.md.
 *
 * <p>Each numeric type gets one name, overloaded over both the primitive
 * array {@code Reader.readLn<Type>s()} produces and the boxed {@code
 * Iterable<T>} a generic {@code Reader.readLn(parser, ArrayList::new)}
 * produces — {@code int[]} and {@code Iterable<Integer>} erase to distinct
 * types, so this overloads cleanly, unlike trying to share one name across
 * {@code Iterable<Integer>} and {@code Iterable<Long>} (see the {@code
 * ofInts}/{@code ofLongs} Javadoc below).
 */
public final class Sum {

    private Sum() {
    }

    /**
     * Returns the sum of {@code values}. No widening: like {@code
     * IntStream.sum()}, which this delegates to, overflow wraps rather than
     * throwing — Java defines integer overflow, unlike C's undefined
     * behavior. Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static int ofInts(int[] values) {
        return Arrays.stream(values).sum();
    }

    /**
     * Returns the sum of {@code values} — the boxed-collection counterpart
     * to {@link #ofInts(int[])}, for {@code List<Integer>}/{@code
     * Set<Integer>} and the like. An overload, not a second method:
     * {@code int[]} and {@code Iterable<Integer>} erase to distinct types,
     * so both fit under {@code ofInts}. (A same-named overload could not
     * cover both {@code Iterable<Integer>} and {@code Iterable<Long>} —
     * those two erase to the same raw {@code Iterable} and collide, which
     * is why this type keeps its own name instead of also being called
     * {@code of}.) Same no-widening contract as the array overload. Empty
     * input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static int ofInts(Iterable<Integer> values) {
        int total = 0;
        for (int v : values) {
            total += v;
        }
        return total;
    }

    /**
     * Returns the sum of {@code values}. No widening, delegating to {@code
     * LongStream.sum()}. Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static long ofLongs(long[] values) {
        return Arrays.stream(values).sum();
    }

    /**
     * Returns the sum of {@code values} — the boxed-collection counterpart
     * to {@link #ofLongs(long[])}. See {@link #ofInts(Iterable)} for why
     * this is an overload of the array method rather than a separate name.
     * Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static long ofLongs(Iterable<Long> values) {
        long total = 0;
        for (long v : values) {
            total += v;
        }
        return total;
    }

    /**
     * Returns the exact sum of {@code values}: the true sum rounded once,
     * so {@code 0.1}, {@code 0.2} and {@code 0.3} sum to {@code 0.6}. A
     * total past the range of a {@code double} gives an infinity, as a
     * plain loop does. Hand-written rather than delegated to {@code
     * DoubleStream.sum()}, whose compensation may carry a rounding error
     * and whose order is unspecified. Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static double ofDoubles(double[] values) {
        ExactSum exact = new ExactSum();
        for (double v : values) {
            exact.add(v);
        }
        return exact.toDouble();
    }

    /**
     * Returns the sum of {@code values} — the boxed-collection counterpart
     * to {@link #ofDoubles(double[])}, under the same exact contract. See
     * {@link #ofInts(Iterable)} for why this is an overload of the array
     * method rather than a separate name. Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static double ofDoubles(Iterable<Double> values) {
        ExactSum exact = new ExactSum();
        for (double v : values) {
            exact.add(v);
        }
        return exact.toDouble();
    }

    /**
     * Returns the exact sum of {@code values}, the true sum rounded once
     * to {@code float}. Hand-written for a second reason too: the JDK has
     * no {@code FloatStream}, so there is no stdlib route at all for this
     * type. Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static float ofFloats(float[] values) {
        ExactSum exact = new ExactSum();
        for (float v : values) {
            exact.add(v);
        }
        return exact.toFloat();
    }

    /**
     * Returns the sum of {@code values} — the boxed-collection counterpart
     * to {@link #ofFloats(float[])}, under the same exact contract. See
     * {@link #ofInts(Iterable)} for why this is an overload of the array
     * method rather than a separate name. Empty input returns 0.
     *
     * @param values the numbers to fold
     * @return the sum of {@code values}
     */
    public static float ofFloats(Iterable<Float> values) {
        ExactSum exact = new ExactSum();
        for (float v : values) {
            exact.add(v);
        }
        return exact.toFloat();
    }

    /** The true sum as non-overlapping doubles (Shewchuk's expansion, the method of Python's {@code math.fsum}). */
    private static final class ExactSum {
        private double[] partials = new double[32];
        private int count;
        private double special;
        private boolean hasSpecial;
        private double hi;
        private double lo;
        private int below;

        void add(double value) {
            if (hasSpecial) {
                special += value;
                return;
            }
            if (Double.isNaN(value) || Double.isInfinite(value)) {
                special = value;
                hasSpecial = true;
                return;
            }
            double x = value;
            int kept = 0;
            for (int j = 0; j < count; j++) {
                double y = partials[j];
                if (Math.abs(x) < Math.abs(y)) {
                    double t = x;
                    x = y;
                    y = t;
                }
                double sum = x + y;
                if (Double.isInfinite(sum)) {
                    special = sum;
                    hasSpecial = true;
                    return;
                }
                double rest = y - (sum - x);
                if (rest != 0.0) {
                    partials[kept++] = rest;
                }
                x = sum;
            }
            if (kept == partials.length) {
                partials = Arrays.copyOf(partials, kept * 2);
            }
            partials[kept] = x;
            count = kept + 1;
        }

        /** Rounds to hi, leaving in lo what was left out and in below how many partials lay under it. */
        private void round() {
            int n = count;
            hi = 0.0;
            lo = 0.0;
            if (n > 0) {
                hi = partials[--n];
                while (n > 0) {
                    double x = hi;
                    double y = partials[--n];
                    hi = x + y;
                    lo = y - (hi - x);
                    if (lo != 0.0) {
                        break;
                    }
                }
            }
            below = n;
        }

        double toDouble() {
            if (hasSpecial) {
                return special;
            }
            round();
            // Rounding hi found a tie, and what lies below it breaks the tie.
            if (below > 0 && ((lo < 0.0 && partials[below - 1] < 0.0) || (lo > 0.0 && partials[below - 1] > 0.0))) {
                double y = lo * 2.0;
                double x = hi + y;
                if (y == x - hi) {
                    hi = x;
                }
            }
            return hi;
        }

        /**
         * The double is first rounded to odd: where something was left below hi and its last bit is even,
         * it moves one step toward the true value. A double whose last bit is odd is never the midpoint of
         * two floats, and stays, so the second rounding cannot be decided wrongly.
         */
        float toFloat() {
            if (hasSpecial) {
                return (float) special;
            }
            round();
            if (lo != 0.0 && Double.isFinite(hi) && (Double.doubleToRawLongBits(hi) & 1L) == 0L) {
                hi = lo > 0.0 ? Math.nextUp(hi) : Math.nextDown(hi);
            }
            return (float) hi;
        }
    }
}
