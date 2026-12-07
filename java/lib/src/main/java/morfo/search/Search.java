package morfo.search;

import java.util.List;

/**
 * Insertion points in an already-sorted sequence: where a value belongs, not
 * whether it is there. Reads no input — compose it with {@code
 * morfo.io.Reader}. See docs/modules/search.md.
 *
 * <p>The port qualifies despite {@code Collections.binarySearch} and {@code
 * Arrays.binarySearch}, which answer a different question. They return
 * <em>some</em> index of an equal element — unspecified which, when the
 * sequence holds several — and the bitwise complement of the insertion point
 * when there is none. Two corrections follow at every call site: the {@code
 * if (i &lt; 0) i = ~i} unpacking, and the fact that even a hit is not the
 * <em>first</em> equal element, so counting a run of equals or inserting
 * before them is still wrong. dotnet/runtime #111500 is open on exactly this
 * in the sibling platform; nothing is agreed, so the port stands.
 *
 * <p>The half-open range {@code [lowerBound(values, x), upperBound(values,
 * x))} is exactly the run of elements equal to {@code x}, and its length is
 * how many there are.
 *
 * <p>Overloads cover the shapes a sorted sequence arrives in here: a {@code
 * List}, an object array, and the three primitive arrays {@code Reader}
 * produces for ordered numbers. Boxing an {@code int[]} into a {@code
 * List<Integer>} to ask where a value belongs is the cost morfo exists to
 * remove.
 */
public final class Search {

    private Search() {
    }

    /**
     * Returns the first position in {@code values} whose element is not less
     * than {@code x} — the insertion point that keeps the sequence sorted and
     * puts {@code x} before its equals:
     * {@code Search.lowerBound(sorted, 7)}.
     *
     * <p>The sequence must already be sorted ascending; an unsorted one gives
     * an unspecified index, never a crash. Empty input and a value above every
     * element both answer with the length. O(log n) comparisons and no
     * allocation, over a {@code List} with random access — a {@code
     * LinkedList} makes each step a walk.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is not less than {@code x}, in
     *     {@code [0, values.size()]}
     */
    public static <T extends Comparable<? super T>> int lowerBound(List<? extends T> values, T x) {
        int lo = 0;
        int hi = values.size();
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values.get(mid).compareTo(x) < 0) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * Returns the first position in {@code values} whose element is greater
     * than {@code x} — the insertion point that puts {@code x} after its
     * equals: {@code Search.upperBound(sorted, 7)}.
     *
     * <p>Same preconditions and cost as {@link #lowerBound(List, Comparable)};
     * the only difference is that an element equal to {@code x} is stepped
     * over rather than stopped at.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is greater than {@code x}, in
     *     {@code [0, values.size()]}
     */
    public static <T extends Comparable<? super T>> int upperBound(List<? extends T> values, T x) {
        int lo = 0;
        int hi = values.size();
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values.get(mid).compareTo(x) <= 0) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #lowerBound(List, Comparable)}, over an object array.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is not less than {@code x}
     */
    public static <T extends Comparable<? super T>> int lowerBound(T[] values, T x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid].compareTo(x) < 0) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #upperBound(List, Comparable)}, over an object array.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is greater than {@code x}
     */
    public static <T extends Comparable<? super T>> int upperBound(T[] values, T x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid].compareTo(x) <= 0) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #lowerBound(List, Comparable)}, over an {@code int} array —
     * the shape {@code Reader.readLnInts()} produces.
     *
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is not less than {@code x}
     */
    public static int lowerBound(int[] values, int x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid] < x) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #upperBound(List, Comparable)}, over an {@code int} array.
     *
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is greater than {@code x}
     */
    public static int upperBound(int[] values, int x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid] <= x) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #lowerBound(List, Comparable)}, over a {@code long} array.
     *
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is not less than {@code x}
     */
    public static int lowerBound(long[] values, long x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid] < x) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #upperBound(List, Comparable)}, over a {@code long} array.
     *
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is greater than {@code x}
     */
    public static int upperBound(long[] values, long x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid] <= x) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #lowerBound(List, Comparable)}, over a {@code double} array.
     * The comparison is the primitive {@code <}, so a {@code NaN} in the
     * sequence has no position and the answer around it is unspecified — the
     * same as any other unsorted input.
     *
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is not less than {@code x}
     */
    public static int lowerBound(double[] values, double x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid] < x) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    /**
     * As {@link #upperBound(List, Comparable)}, over a {@code double} array.
     * Same {@code NaN} caveat as {@link #lowerBound(double[], double)}.
     *
     * @param values the sequence, sorted ascending
     * @param x the value to place
     * @return the first index whose element is greater than {@code x}
     */
    public static int upperBound(double[] values, double x) {
        int lo = 0;
        int hi = values.length;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (values[mid] <= x) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }
}
