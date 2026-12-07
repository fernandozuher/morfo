package morfo.math;

/**
 * Bit counts the JDK spells as arithmetic on another count:
 * {@code Bits.width(n)} is the number of bits needed to write {@code n}.
 * See docs/modules/math.md.
 *
 * <p>The JDK route is {@code 32 - Integer.numberOfLeadingZeros(n)}, which is
 * correct and writes the type's width into the call site, where it goes
 * wrong the day the variable becomes a {@code long} and the {@code 32} stays.
 * The overloads here pick the width from the argument's type.
 *
 * <p>{@code popcount} and {@code trailing_zeros} are not here:
 * {@code Integer.bitCount} and {@code Integer.numberOfTrailingZeros} already
 * answer them in one call.
 */
public final class Bits {

    private Bits() {
    }

    /**
     * Returns the number of bits needed to write {@code n}: the position of
     * its highest one bit plus one, and {@code 0} for {@code 0} —
     * {@code Bits.width(10)} is {@code 4}, since 10 is {@code 1010}.
     *
     * <p>A negative {@code n} has its sign bit set, so its width is the
     * type's, {@code 32}: the two's-complement width, as C++'s
     * {@code std::bit_width} gives for the same bits read unsigned, and not
     * the width of the magnitude that Python's {@code int.bit_length}
     * measures. O(1), one leading-zero count.
     *
     * @param n the number to measure
     * @return the bits needed to write {@code n}, in {@code [0, 32]}
     */
    public static int width(int n) {
        return Integer.SIZE - Integer.numberOfLeadingZeros(n);
    }

    /**
     * Returns the number of bits needed to write {@code n}, as
     * {@link #width(int)} does for an {@code int}: {@code 0} for {@code 0},
     * and {@code 64} for a negative {@code n}. O(1).
     *
     * @param n the number to measure
     * @return the bits needed to write {@code n}, in {@code [0, 64]}
     */
    public static int width(long n) {
        return Long.SIZE - Long.numberOfLeadingZeros(n);
    }
}
