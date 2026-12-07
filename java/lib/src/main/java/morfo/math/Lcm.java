package morfo.math;

/**
 * Folds the least common multiple over a collection of integers — the
 * counterpart to {@link Gcd}, which the JDK also lacks for primitives.
 * See docs/modules/math.md.
 *
 * <p>Same overload shape as {@link Gcd} and {@link Sum}, for the same
 * erasure reason.
 */
public final class Lcm {

    private Lcm() {
    }

    /**
     * Returns the lcm of {@code values}. Empty input gives 1, the fold's
     * identity (lcm(1, x) = x); any 0 makes the result 0. Each step
     * divides by the gcd before multiplying (a / g * b), keeping the
     * intermediate as small as the math allows — but a true lcm outside
     * the type wraps, Java's defined overflow behavior, same as
     * {@link Sum}.
     *
     * @param values the numbers to fold
     * @return the lcm of {@code values}
     */
    public static int ofInts(int[] values) {
        int acc = 1;
        for (int v : values) {
            if (v == 0) {
                return 0;
            }
            acc = Math.abs(acc / Gcd.gcd(acc, v) * v);
        }
        return acc;
    }

    /**
     * Returns the lcm of {@code values} — the boxed-collection
     * counterpart to {@link #ofInts(int[])}, same contract.
     *
     * @param values the numbers to fold
     * @return the lcm of {@code values}
     */
    public static int ofInts(Iterable<Integer> values) {
        int acc = 1;
        for (int v : values) {
            if (v == 0) {
                return 0;
            }
            acc = Math.abs(acc / Gcd.gcd(acc, v) * v);
        }
        return acc;
    }

    /**
     * Returns the lcm of {@code values}. Same contract as
     * {@link #ofInts(int[])}.
     *
     * @param values the numbers to fold
     * @return the lcm of {@code values}
     */
    public static long ofLongs(long[] values) {
        long acc = 1;
        for (long v : values) {
            if (v == 0) {
                return 0;
            }
            acc = Math.abs(acc / Gcd.gcd(acc, v) * v);
        }
        return acc;
    }

    /**
     * Returns the lcm of {@code values} — the boxed-collection
     * counterpart to {@link #ofLongs(long[])}, same contract.
     *
     * @param values the numbers to fold
     * @return the lcm of {@code values}
     */
    public static long ofLongs(Iterable<Long> values) {
        long acc = 1;
        for (long v : values) {
            if (v == 0) {
                return 0;
            }
            acc = Math.abs(acc / Gcd.gcd(acc, v) * v);
        }
        return acc;
    }
}
