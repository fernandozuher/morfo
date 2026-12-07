package morfo.math;

/**
 * Addition and subtraction that <strong>clamp</strong> at the type's bounds
 * instead of overflowing: {@code Saturating.add(Integer.MAX_VALUE, 1)} is
 * {@code Integer.MAX_VALUE}. See docs/modules/math.md.
 *
 * <p>The port qualifies for the widening fold. {@code Math.clamp((long) a + b,
 * Integer.MIN_VALUE, Integer.MAX_VALUE)} is correct for {@code int} and has no
 * equivalent for {@code long}, which is the width where saturating arithmetic
 * matters most — there is no wider primitive to widen into. Both widths are
 * shipped here, and the {@code long} arm detects the overflow directly with a
 * sign test rather than provoking it and catching {@code
 * ArithmeticException}: the exception route pays for a stack trace on exactly
 * the input the caller expected.
 *
 * <p>Overflow is <em>defined</em> in Java, unlike C, so the sign test below is
 * reading a wrapped result rather than relying on undefined behavior. It is
 * the same test {@code Math.addExact} makes before it throws.
 */
public final class Saturating {

    private Saturating() {
    }

    /**
     * Returns {@code a + b}, clamped to {@code Integer.MIN_VALUE} and
     * {@code Integer.MAX_VALUE}: {@code Saturating.add(count, step)}.
     *
     * <p>The sum is computed in {@code long}, where an {@code int} pair cannot
     * overflow, and then clamped — the widening fold, which is correct at this
     * width.
     *
     * @param a the left addend
     * @param b the right addend
     * @return the sum, or the nearer {@code int} bound if it does not fit
     */
    public static int add(int a, int b) {
        return Math.clamp((long) a + (long) b, Integer.MIN_VALUE, Integer.MAX_VALUE);
    }

    /**
     * Returns {@code a - b}, clamped to {@code Integer.MIN_VALUE} and
     * {@code Integer.MAX_VALUE}.
     *
     * <p>Widened the same way as {@link #add(int, int)}, which also covers
     * {@code Saturating.sub(0, Integer.MIN_VALUE)} — the negation that has no
     * {@code int} answer.
     *
     * @param a the minuend
     * @param b the subtrahend
     * @return the difference, or the nearer {@code int} bound if it does not
     *     fit
     */
    public static int sub(int a, int b) {
        return Math.clamp((long) a - (long) b, Integer.MIN_VALUE, Integer.MAX_VALUE);
    }

    /**
     * Returns {@code a + b}, clamped to {@code Long.MIN_VALUE} and
     * {@code Long.MAX_VALUE}.
     *
     * <p>No wider primitive exists, so the overflow is detected from the
     * signs: a sum overflows only when both addends share a sign and the
     * result does not, which is what {@code ((a ^ r) & (b ^ r)) < 0} asks in
     * one branch. The clamp then goes to the bound the addends were heading
     * for.
     *
     * @param a the left addend
     * @param b the right addend
     * @return the sum, or the nearer {@code long} bound if it does not fit
     */
    public static long add(long a, long b) {
        long sum = a + b;
        if (((a ^ sum) & (b ^ sum)) < 0) {
            return a > 0 ? Long.MAX_VALUE : Long.MIN_VALUE;
        }
        return sum;
    }

    /**
     * Returns {@code a - b}, clamped to {@code Long.MIN_VALUE} and
     * {@code Long.MAX_VALUE}.
     *
     * <p>The mirror sign test: a difference overflows only when the operands
     * have different signs and the result's sign differs from the minuend's.
     * {@code Saturating.sub(0, Long.MIN_VALUE)} is {@code Long.MAX_VALUE},
     * where plain negation wraps back to {@code Long.MIN_VALUE}.
     *
     * @param a the minuend
     * @param b the subtrahend
     * @return the difference, or the nearer {@code long} bound if it does not
     *     fit
     */
    public static long sub(long a, long b) {
        long difference = a - b;
        if (((a ^ b) & (a ^ difference)) < 0) {
            return a >= 0 ? Long.MAX_VALUE : Long.MIN_VALUE;
        }
        return difference;
    }
}
