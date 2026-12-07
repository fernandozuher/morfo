package morfo.math;

/**
 * Modular exponentiation over the primitive integers:
 * {@code Modular.pow(base, exp, mod)} is {@code base} raised to {@code exp},
 * modulo {@code mod}, computed by square-and-multiply without ever building
 * the power. See docs/modules/math.md.
 *
 * <p>The JDK's only spelling is {@code BigInteger.modPow}, which allocates
 * three big integers to raise one {@code int}. The hand-written loop that
 * replaces it is right only while {@code mod * mod} fits the type, which for
 * {@code long} means a modulus below 2<sup>31</sup>; this class is right for
 * every modulus the type holds.
 *
 * <p>Both overloads share one contract: the result is always in
 * {@code [0, mod)} — a negative {@code base} is reduced first, so
 * {@code Modular.pow(-2, 3, 5)} is {@code 2}, the mathematical residue and
 * not the {@code -3} Java's {@code %} would give — and {@code exp == 0} gives
 * {@code 1 % mod}, which is {@code 0} when {@code mod} is {@code 1}.
 */
public final class Modular {

    private Modular() {
    }

    /**
     * Returns {@code base} raised to {@code exp}, modulo {@code mod}, in
     * {@code [0, mod)}: {@code Modular.pow(3, 200, 1_000_000_007)}.
     *
     * <p>Every product is taken in {@code long}, where two residues below
     * 2<sup>31</sup> cannot overflow. O(log exp) multiplications, O(1) space.
     *
     * @param base the number raised; negative values are reduced into
     *     {@code [0, mod)} first
     * @param exp the exponent, at least {@code 0}
     * @param mod the modulus, at least {@code 1}
     * @return {@code base}<sup>{@code exp}</sup> mod {@code mod}, in
     *     {@code [0, mod)}
     * @throws IllegalArgumentException if {@code mod < 1} or {@code exp < 0}
     */
    public static int pow(int base, int exp, int mod) {
        return (int) pow((long) base, (long) exp, (long) mod);
    }

    /**
     * Returns {@code base} raised to {@code exp}, modulo {@code mod}, in
     * {@code [0, mod)}: {@code Modular.pow(a, b, m)}.
     *
     * <p>No overflow for any {@code mod} up to {@code Long.MAX_VALUE}. A
     * product of two residues is read whole through {@code Math.multiplyHigh}:
     * where its high half is zero the low half is the product and one
     * {@code %} reduces it, which covers every modulus below 2<sup>31</sup>
     * and most products above it. Where the product needs more than 63 bits
     * its two halves are divided by {@code mod} as a 128-bit number, in two
     * steps of {@code Long.divideUnsigned}. O(log exp) multiplications, each
     * O(1); O(1) space.
     *
     * @param base the number raised; negative values are reduced into
     *     {@code [0, mod)} first
     * @param exp the exponent, at least {@code 0}
     * @param mod the modulus, at least {@code 1}
     * @return {@code base}<sup>{@code exp}</sup> mod {@code mod}, in
     *     {@code [0, mod)}
     * @throws IllegalArgumentException if {@code mod < 1} or {@code exp < 0}
     */
    public static long pow(long base, long exp, long mod) {
        if (mod < 1) {
            throw new IllegalArgumentException("mod must be at least 1: " + mod);
        }
        if (exp < 0) {
            throw new IllegalArgumentException("exp must be at least 0: " + exp);
        }
        long result = 1 % mod;
        long square = Math.floorMod(base, mod);
        while (exp > 0) {
            if ((exp & 1) != 0) {
                result = mulMod(result, square, mod);
            }
            exp >>= 1;
            if (exp > 0) {
                square = mulMod(square, square, mod);
            }
        }
        return result;
    }

    // a and b are residues in [0, mod), so neither is negative.
    private static long mulMod(long a, long b, long mod) {
        long low = a * b;
        long high = Math.multiplyHigh(a, b);
        if (high == 0) {
            return low >= 0 ? low % mod : Long.remainderUnsigned(low, mod);
        }
        // The product is high * 2^64 + low, and high < mod, since a and b
        // are. What follows is its long division by mod in digits of 32
        // bits (Knuth's Algorithm D, as Hacker's Delight's divlu), keeping
        // the remainder: mod is shifted until its top bit is set, the
        // product with it, and two digits of the quotient are taken out.
        int shift = Long.numberOfLeadingZeros(mod); // at least 1: mod is positive
        long divisor = mod << shift;
        long top = high << shift | low >>> (64 - shift);
        long rest = low << shift;
        long left = afterDigit(top, rest >>> 32, divisor);
        return afterDigit(left, rest & LOW_DIGIT, divisor) >>> shift;
    }

    private static final long DIGIT = 1L << 32;
    private static final long LOW_DIGIT = DIGIT - 1;

    // One step of the long division: what is left of top * 2^32 + digit
    // once divisor has been taken out of it as often as it goes, which is
    // less than 2^32 times. Every value here is unsigned, and the last
    // line wraps as the algorithm means it to.
    private static long afterDigit(long top, long digit, long divisor) {
        long high = divisor >>> 32;
        long low = divisor & LOW_DIGIT;
        long quotient = Long.divideUnsigned(top, high);
        long remainder = top - quotient * high;
        // The estimate from the divisor's top digit is at most two too large.
        while (Long.compareUnsigned(quotient, DIGIT) >= 0
                || Long.compareUnsigned(quotient * low, (remainder << 32) + digit) > 0) {
            quotient--;
            remainder += high;
            if (Long.compareUnsigned(remainder, DIGIT) >= 0) {
                break;
            }
        }
        return (top << 32) + digit - quotient * divisor;
    }
}
