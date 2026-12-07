package morfo.io;

import java.math.BigDecimal;
import java.math.MathContext;
import java.math.RoundingMode;
import java.util.Collection;
import java.util.stream.Collectors;
import java.util.stream.IntStream;
import java.util.stream.LongStream;

/**
 * Static stdout-writing helpers.
 *
 * <p>Primitive array overloads exist alongside the generic {@code
 * Collection<T>} ones for the same reason {@link Reader}'s {@code
 * readLnInts}/{@code readLnLongs}/{@code readLnFloats}/{@code
 * readLnDoubles} do: generics erase to {@code Object} and cannot accept a
 * primitive array. The numeric set covered here (int, long, float, double)
 * matches the C port's {@code morfo_print}, not Java's own eight-primitive
 * {@code readLn} family — output has no boolean/byte/short/char-specific
 * formatting concern the way parsing a token does.
 *
 * <p>A {@code double} or a {@code float}, primitive or boxed, is written as
 * the shortest decimal text that reads back as the same value, with no
 * exponent and no trailing {@code .0}: {@code 1e7} is {@code 10000000}, not
 * {@code Double.toString}'s {@code 1.0E7}. {@code NaN} and the infinities
 * keep the names {@code Double.toString} gives them.
 *
 * <p>See docs/modules/io-output.md.
 */
public final class Writer {
    private Writer() {
    }

    /**
     * How much output accumulates before a chunk is pushed to {@code System.out}.
     *
     * <p>{@code System.out} is auto-flushing, so a {@code println} per element is
     * one {@code write(2)} syscall per line — 20 000 of them for a 20 000-line
     * answer, against 25 for the same output through this buffer. Every {@code
     * println} below therefore buffers and flushes before returning: within the
     * call, so nothing stays buffered past it, and through {@code System.out}
     * rather than around it, so output still interleaves in order with the
     * caller's own printing.
     */
    private static final int PRINTLN_BUFFER = 1 << 16;

    /**
     * Pushes {@code buffer} to {@code System.out} and empties it, once it has
     * grown past {@link #PRINTLN_BUFFER}.
     *
     * @param buffer the pending output
     */
    private static void drainIfFull(StringBuilder buffer) {
        if (buffer.length() >= PRINTLN_BUFFER) {
            System.out.print(buffer);
            buffer.setLength(0);
        }
    }

    /**
     * Pushes whatever is left in {@code buffer} to {@code System.out}.
     *
     * @param buffer the pending output
     */
    private static void drain(StringBuilder buffer) {
        if (buffer.length() > 0) {
            System.out.print(buffer);
            buffer.setLength(0);
        }
    }

    /**
     * Appends {@code value} as the shortest decimal text that reads back as
     * the same {@code double}, with no exponent.
     *
     * @param buffer the output so far
     * @param value the value to write
     */
    private static void append(StringBuilder buffer, double value) {
        int from = buffer.length();
        buffer.append(value);
        plain(buffer, from, false);
    }

    /**
     * Appends {@code value} as the shortest decimal text that reads back as
     * the same {@code float}, with no exponent.
     *
     * @param buffer the output so far
     * @param value the value to write
     */
    private static void append(StringBuilder buffer, float value) {
        int from = buffer.length();
        buffer.append(value);
        plain(buffer, from, true);
    }

    /**
     * Appends {@code value} as {@code print} and {@code println} write an
     * element: a boxed {@code double} or {@code float} as the primitive is
     * written, anything else as its own {@code toString}.
     *
     * @param buffer the output so far
     * @param value the element to write
     */
    private static void append(StringBuilder buffer, Object value) {
        if (value instanceof Double boxed) {
            append(buffer, boxed.doubleValue());
        } else if (value instanceof Float boxed) {
            append(buffer, boxed.floatValue());
        } else {
            buffer.append(value);
        }
    }

    /**
     * The text of one element, as {@link #append(StringBuilder, Object)}
     * writes it.
     *
     * @param value the element to write
     * @return its text
     */
    private static String text(Object value) {
        if (value instanceof Double || value instanceof Float) {
            StringBuilder buffer = new StringBuilder();
            append(buffer, value);
            return buffer.toString();
        }
        return String.valueOf(value);
    }

    /**
     * Rewrites what {@code Double.toString} or {@code Float.toString} left at
     * the end of {@code buffer} with no exponent and no trailing {@code .0}.
     *
     * <p>Under ten million and from a thousandth up the host's text holds no
     * exponent, and losing a {@code .0} is all there is to do: {@code -0.0}
     * becomes {@code -0}, and {@code NaN} and {@code Infinity} pass as they
     * are. Outside that range the digits are the host's and the point is
     * moved, zeros filling the gap either way.
     *
     * <p>The host never writes fewer than two digits, so the smallest
     * subnormals come as {@code 4.9E-324} where {@code 5E-324} reads back as
     * the same value: one digit is tried before the two are kept.
     *
     * @param buffer the output, ending in the host's text of one value
     * @param from where that text starts
     * @param narrow whether the value is a {@code float}
     */
    private static void plain(StringBuilder buffer, int from, boolean narrow) {
        int end = buffer.length();
        if (buffer.indexOf("E", from) < 0) {
            if (end - from > 2 && buffer.charAt(end - 2) == '.' && buffer.charAt(end - 1) == '0') {
                buffer.setLength(end - 2);
            }
            return;
        }
        String host = buffer.substring(from);
        BigDecimal digits = new BigDecimal(host);
        if (digits.precision() == 2) {
            for (RoundingMode mode : ONE_DIGIT) {
                BigDecimal shorter = digits.round(new MathContext(1, mode));
                boolean same = narrow
                    ? Float.parseFloat(shorter.toString()) == Float.parseFloat(host)
                    : Double.parseDouble(shorter.toString()) == Double.parseDouble(host);
                if (same) {
                    digits = shorter;
                    break;
                }
            }
        }
        buffer.setLength(from);
        buffer.append(digits.stripTrailingZeros().toPlainString());
    }

    /** The one-digit neighbours of a two-digit decimal, the nearer one first. */
    private static final RoundingMode[] ONE_DIGIT = {RoundingMode.HALF_EVEN, RoundingMode.DOWN, RoundingMode.UP};

    /**
     * Prints every element of values on one line, joined by sep.
     *
     * @param <T> the element type
     * @param values the values to print
     * @param sep the separator placed between elements
     */
    public static <T> void print(Collection<T> values, String sep) {
        System.out.println(values.stream().map(Writer::text).collect(Collectors.joining(sep)));
    }

    /**
     * Prints every element of values on one line, space-separated.
     *
     * @param <T> the element type
     * @param values the values to print
     */
    public static <T> void print(Collection<T> values) {
        print(values, " ");
    }

    /**
     * Prints every element of {@code values} on one line, joined by {@code sep}.
     *
     * @param values the values to print
     * @param sep the separator placed between elements
     */
    public static void print(int[] values, String sep) {
        System.out.println(IntStream.of(values).mapToObj(String::valueOf).collect(Collectors.joining(sep)));
    }

    /**
     * Prints every element of {@code values} on one line, space-separated.
     *
     * @param values the values to print
     */
    public static void print(int[] values) {
        print(values, " ");
    }

    /**
     * Prints every element of {@code values} on one line, joined by {@code sep}.
     *
     * @param values the values to print
     * @param sep the separator placed between elements
     */
    public static void print(long[] values, String sep) {
        System.out.println(LongStream.of(values).mapToObj(String::valueOf).collect(Collectors.joining(sep)));
    }

    /**
     * Prints every element of {@code values} on one line, space-separated.
     *
     * @param values the values to print
     */
    public static void print(long[] values) {
        print(values, " ");
    }

    /**
     * Prints every element of {@code values} on one line, joined by {@code sep}.
     *
     * @param values the values to print
     * @param sep the separator placed between elements
     */
    public static void print(float[] values, String sep) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < values.length; i++) {
            if (i > 0) sb.append(sep);
            append(sb, values[i]);
        }
        System.out.println(sb);
    }

    /**
     * Prints every element of {@code values} on one line, space-separated.
     *
     * @param values the values to print
     */
    public static void print(float[] values) {
        print(values, " ");
    }

    /**
     * Prints every element of {@code values} on one line, joined by {@code sep}.
     *
     * @param values the values to print
     * @param sep the separator placed between elements
     */
    public static void print(double[] values, String sep) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < values.length; i++) {
            if (i > 0) sb.append(sep);
            append(sb, values[i]);
        }
        System.out.println(sb);
    }

    /**
     * Prints every element of {@code values} on one line, space-separated.
     *
     * @param values the values to print
     */
    public static void print(double[] values) {
        print(values, " ");
    }

    /**
     * Prints each element of values on its own line.
     *
     * <p>Takes {@code Iterable<T>} rather than {@code Collection<T>}: this one
     * only iterates, so a lazy source — a {@code Stream}'s {@code ::iterator},
     * or any custom iterable — prints without being collected into a list
     * first. {@code print} still needs {@code Collection<T>} for {@code
     * stream()}.
     *
     * @param <T> the element type
     * @param values the values to print, one per line
     */
    public static <T> void println(Iterable<T> values) {
        StringBuilder buffer = new StringBuilder(PRINTLN_BUFFER);
        for (T value : values) {
            append(buffer, value);
            buffer.append('\n');
            drainIfFull(buffer);
        }
        drain(buffer);
    }

    /**
     * Prints each element of {@code values} on its own line.
     *
     * @param values the values to print
     */
    public static void println(int[] values) {
        StringBuilder buffer = new StringBuilder(PRINTLN_BUFFER);
        for (int value : values) {
            buffer.append(value).append('\n');
            drainIfFull(buffer);
        }
        drain(buffer);
    }

    /**
     * Prints each element of {@code values} on its own line.
     *
     * @param values the values to print
     */
    public static void println(long[] values) {
        StringBuilder buffer = new StringBuilder(PRINTLN_BUFFER);
        for (long value : values) {
            buffer.append(value).append('\n');
            drainIfFull(buffer);
        }
        drain(buffer);
    }

    /**
     * Prints each element of {@code values} on its own line.
     *
     * @param values the values to print
     */
    public static void println(float[] values) {
        StringBuilder buffer = new StringBuilder(PRINTLN_BUFFER);
        for (float value : values) {
            append(buffer, value);
            buffer.append('\n');
            drainIfFull(buffer);
        }
        drain(buffer);
    }

    /**
     * Prints each element of {@code values} on its own line.
     *
     * @param values the values to print
     */
    public static void println(double[] values) {
        StringBuilder buffer = new StringBuilder(PRINTLN_BUFFER);
        for (double value : values) {
            append(buffer, value);
            buffer.append('\n');
            drainIfFull(buffer);
        }
        drain(buffer);
    }
}
