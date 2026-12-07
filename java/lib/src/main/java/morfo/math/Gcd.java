package morfo.math;

/**
 * Folds the greatest common divisor over a collection of integers —
 * primitives the JDK has no gcd for ({@code BigInteger.gcd} being the
 * only spelling it ships). See docs/modules/math.md.
 *
 * <p>One name per numeric type with an array and a boxed overload each,
 * exactly {@link Sum}'s shape and for {@link Sum}'s reason: generics
 * erase, so no single method can take both {@code int[]} and {@code
 * Iterable<Integer>} — nor share one name across {@code
 * Iterable<Integer>} and {@code Iterable<Long>}, which erase to the same
 * raw {@code Iterable}.
 */
public final class Gcd {

    private Gcd() {
    }

    /**
     * Returns the gcd of {@code values}. Empty input gives 0, the fold's
     * identity (gcd(0, x) = x). The result is never negative — gcd of
     * {-4, 6} is 2 — except for the one value with no non-negative
     * absolute, {@code MIN_VALUE}, which wraps to itself, Java's defined
     * overflow behavior.
     *
     * <p>Returns as soon as the running gcd reaches 1, since nothing
     * divides 1 but itself and no later element can change the answer.
     *
     * @param values the numbers to fold
     * @return the gcd of {@code values}
     */
    public static int ofInts(int[] values) {
        int acc = 0;
        for (int v : values) {
            acc = gcd(acc, v);
            if (acc == 1) {
                return 1;
            }
        }
        return acc;
    }

    /**
     * Returns the gcd of {@code values} — the boxed-collection
     * counterpart to {@link #ofInts(int[])}, same contract.
     *
     * @param values the numbers to fold
     * @return the gcd of {@code values}
     */
    public static int ofInts(Iterable<Integer> values) {
        int acc = 0;
        for (int v : values) {
            acc = gcd(acc, v);
            if (acc == 1) {
                return 1;
            }
        }
        return acc;
    }

    /**
     * Returns the gcd of {@code values}. Same contract as
     * {@link #ofInts(int[])}.
     *
     * @param values the numbers to fold
     * @return the gcd of {@code values}
     */
    public static long ofLongs(long[] values) {
        long acc = 0;
        for (long v : values) {
            acc = gcd(acc, v);
            if (acc == 1) {
                return 1;
            }
        }
        return acc;
    }

    /**
     * Returns the gcd of {@code values} — the boxed-collection
     * counterpart to {@link #ofLongs(long[])}, same contract.
     *
     * @param values the numbers to fold
     * @return the gcd of {@code values}
     */
    public static long ofLongs(Iterable<Long> values) {
        long acc = 0;
        for (long v : values) {
            acc = gcd(acc, v);
            if (acc == 1) {
                return 1;
            }
        }
        return acc;
    }

    static int gcd(int a, int b) {
        while (b != 0) {
            int r = a % b;
            a = b;
            b = r;
        }
        return Math.abs(a);
    }

    static long gcd(long a, long b) {
        while (b != 0) {
            long r = a % b;
            a = b;
            b = r;
        }
        return Math.abs(a);
    }
}
