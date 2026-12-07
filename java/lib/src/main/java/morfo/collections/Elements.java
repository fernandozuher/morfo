package morfo.collections;

import java.util.List;

/**
 * Positional access with negative indices, which no Java sequence accepts:
 * -1 is the last element, {@code -size} the first. Reads no input — compose it
 * with {@code morfo.io.Reader}. See docs/modules/collections.md.
 *
 * <p>One overload per shape {@code Reader} produces, since a Java array is not
 * a {@code List} and a primitive array is not a {@code T[]}. Access is
 * read-only: Java has no reference an accessor could return, so unlike the C++
 * and C ports there is no assignable form.
 */
public final class Elements {

    private Elements() {
    }

    /**
     * Returns the element at {@code index}, counting from the end when it is
     * negative: {@code Elements.at(Reader.readLnInts(), -1)}.
     *
     * @param <T> the element type
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the list
     */
    public static <T> T at(List<T> values, int index) {
        return values.get(resolve(index, values.size()));
    }

    /**
     * As {@link #at(List, int)}, over an object array.
     *
     * @param <T> the element type
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static <T> T at(T[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code boolean} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static boolean at(boolean[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code byte} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static byte at(byte[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code short} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static short at(short[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code char} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static char at(char[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over an {@code int} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static int at(int[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code long} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static long at(long[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code float} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static float at(float[] values, int index) {
        return values[resolve(index, values.length)];
    }

    /**
     * As {@link #at(List, int)}, over a {@code double} array.
     *
     * @param values the sequence to index into
     * @param index the position, negative to count from the end
     * @return the element at that position
     * @throws IndexOutOfBoundsException if the index lands outside the array
     */
    public static double at(double[] values, int index) {
        return values[resolve(index, values.length)];
    }

    private static int resolve(int index, int size) {
        int resolved = index < 0 ? index + size : index;
        if (resolved < 0 || resolved >= size) {
            throw new IndexOutOfBoundsException(
                    "Index " + index + " out of bounds for length " + size);
        }
        return resolved;
    }
}
