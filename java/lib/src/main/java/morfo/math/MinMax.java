package morfo.math;

import java.util.Iterator;
import java.util.NoSuchElementException;

/**
 * The smallest and the largest element of a sequence together, in
 * <strong>one</strong> pass: {@code MinMax.of(arr).min()} and
 * {@code MinMax.of(arr).max()}. See docs/modules/math.md.
 *
 * <p>The JDK spellings are two passes — {@code Collections.min} and
 * {@code Collections.max}, or two streams — which is correct over an array
 * and wrong over an {@code Iterable} that can be walked once, where the
 * second pass finds nothing. {@code IntStream.summaryStatistics()} does it in
 * one pass for {@code int}, {@code long} and {@code double} only, and
 * computes a sum and a count nobody asked for.
 *
 * <p>Every arm shares one contract. Ties keep the <strong>first</strong> of
 * the equal smallest and the first of the equal largest, which only an
 * object arm can tell apart. An empty input throws
 * {@code NoSuchElementException}, as {@code Collections.max} does. O(n)
 * comparisons, O(1) space.
 *
 * <p>Java has no tuple, so each arm returns a record — {@link IntPair},
 * {@link LongPair}, {@link DoublePair} and {@link Pair} — whose accessors
 * read {@code min()} and {@code max()} whatever the element type, so
 * {@code var range = MinMax.of(values);} reads the same over all four.
 */
public final class MinMax {

    private MinMax() {
    }

    /**
     * The smallest and the largest of an {@code int} sequence.
     *
     * @param min the smallest element
     * @param max the largest element
     */
    public record IntPair(int min, int max) {
    }

    /**
     * The smallest and the largest of a {@code long} sequence.
     *
     * @param min the smallest element
     * @param max the largest element
     */
    public record LongPair(long min, long max) {
    }

    /**
     * The smallest and the largest of a {@code double} sequence.
     *
     * @param min the smallest element
     * @param max the largest element
     */
    public record DoublePair(double min, double max) {
    }

    /**
     * The smallest and the largest of a sequence of objects.
     *
     * @param <T> the element type
     * @param min the first of the equal smallest elements
     * @param max the first of the equal largest elements
     */
    public record Pair<T>(T min, T max) {
    }

    /**
     * Returns the smallest and the largest of {@code values}, in one pass:
     * {@code MinMax.of(arr)} — the shape {@code Reader.readLnInts()}
     * produces.
     *
     * @param values the numbers to scan, at least one
     * @return the smallest and the largest element
     * @throws NoSuchElementException if {@code values} is empty
     */
    public static IntPair of(int[] values) {
        if (values.length == 0) {
            throw new NoSuchElementException("minmax of an empty sequence");
        }
        int min = values[0];
        int max = values[0];
        for (int i = 1; i < values.length; i++) {
            int value = values[i];
            if (value < min) {
                min = value;
            } else if (value > max) {
                max = value;
            }
        }
        return new IntPair(min, max);
    }

    /**
     * Returns the smallest and the largest of {@code values}, in one pass.
     * Same contract as {@link #of(int[])}.
     *
     * @param values the numbers to scan, at least one
     * @return the smallest and the largest element
     * @throws NoSuchElementException if {@code values} is empty
     */
    public static LongPair of(long[] values) {
        if (values.length == 0) {
            throw new NoSuchElementException("minmax of an empty sequence");
        }
        long min = values[0];
        long max = values[0];
        for (int i = 1; i < values.length; i++) {
            long value = values[i];
            if (value < min) {
                min = value;
            } else if (value > max) {
                max = value;
            }
        }
        return new LongPair(min, max);
    }

    /**
     * Returns the smallest and the largest of {@code values}, in one pass.
     *
     * <p>Ordered by {@code Double.compare}, the total order
     * {@code Arrays.sort(double[])} and the object arm's {@code compareTo}
     * use: {@code -0.0} before {@code 0.0} and {@code NaN} after every other
     * value, wherever it stands. So the answer is the two ends of the sorted
     * array, and the same over a {@code double[]} and a {@code List<Double>}.
     *
     * @param values the numbers to scan, at least one
     * @return the smallest and the largest element
     * @throws NoSuchElementException if {@code values} is empty
     */
    public static DoublePair of(double[] values) {
        if (values.length == 0) {
            throw new NoSuchElementException("minmax of an empty sequence");
        }
        double min = values[0];
        double max = values[0];
        for (int i = 1; i < values.length; i++) {
            double value = values[i];
            if (Double.compare(value, min) < 0) {
                min = value;
            } else if (Double.compare(value, max) > 0) {
                max = value;
            }
        }
        return new DoublePair(min, max);
    }

    /**
     * Returns the smallest and the largest of {@code values}, ordered by the
     * element type's own {@code compareTo}, in one pass:
     * {@code MinMax.of(words)}.
     *
     * <p>Walks {@code values} exactly once, so an {@code Iterable} that can
     * only be iterated once is safe. Of equal elements the first met is kept
     * for each answer.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the elements to scan, at least one
     * @return the first of the smallest and the first of the largest element
     * @throws NoSuchElementException if {@code values} is empty
     */
    public static <T extends Comparable<? super T>> Pair<T> of(Iterable<? extends T> values) {
        Iterator<? extends T> it = values.iterator();
        if (!it.hasNext()) {
            throw new NoSuchElementException("minmax of an empty sequence");
        }
        T min = it.next();
        T max = min;
        while (it.hasNext()) {
            T value = it.next();
            if (value.compareTo(min) < 0) {
                min = value;
            } else if (value.compareTo(max) > 0) {
                max = value;
            }
        }
        return new Pair<>(min, max);
    }
}
