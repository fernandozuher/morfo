package morfo.collections;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.ListIterator;
import java.util.Map;
import java.util.Objects;
import java.util.RandomAccess;
import java.util.concurrent.ThreadLocalRandom;
import java.util.function.BiPredicate;
import java.util.function.Function;

/**
 * Questions and rearrangements over an already-materialized sequence that the
 * JDK leaves to a loop or to a fold with a boundary in it. Reads no input —
 * compose it with {@code morfo.io.Reader}. See docs/modules/collections.md.
 *
 * <p>A holder of its own rather than more methods on {@link Elements}, which
 * is about reaching one element by position; these take a whole sequence and
 * answer about all of it.
 */
public final class Sequences {

    private Sequences() {
    }

    /**
     * Returns whether {@code values} is in ascending order, comparing each
     * element with the one before it: {@code Sequences.isSorted(values)}.
     *
     * <p>Non-strict — equal neighbours are sorted — and true of an empty or
     * one-element sequence. Exits at the first pair out of order. O(n)
     * comparisons, O(1) space.
     *
     * <p>The JDK has no spelling for this. The fold is
     * {@code IntStream.range(0, n - 1).allMatch(i -> ...)}, which is a place
     * to get {@code n - 1}, {@code i + 1} and the empty case wrong for a
     * question with a one-word name.
     *
     * <p>Ordering is the element type's own {@code compareTo}, which is total:
     * for {@code Double} that puts {@code NaN} above every other value and
     * equal to itself, so a sequence with one trailing {@code NaN} is sorted
     * here where the primitive {@code <=} would call it unsorted. See
     * {@link #isSorted(double[])} for the arm that uses {@code <=}.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence to inspect
     * @return whether every element is at least the one before it
     */
    public static <T extends Comparable<? super T>> boolean isSorted(Iterable<? extends T> values) {
        Iterator<? extends T> it = values.iterator();
        if (!it.hasNext()) {
            return true;
        }
        T previous = it.next();
        while (it.hasNext()) {
            T current = it.next();
            if (previous.compareTo(current) > 0) {
                return false;
            }
            previous = current;
        }
        return true;
    }

    /**
     * As {@link #isSorted(Iterable)}, over an object array.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence to inspect
     * @return whether every element is at least the one before it
     */
    public static <T extends Comparable<? super T>> boolean isSorted(T[] values) {
        for (int i = 1; i < values.length; i++) {
            if (values[i - 1].compareTo(values[i]) > 0) {
                return false;
            }
        }
        return true;
    }

    /**
     * As {@link #isSorted(Iterable)}, over an {@code int} array — the shape
     * {@code Reader.readLnInts()} produces.
     *
     * @param values the sequence to inspect
     * @return whether every element is at least the one before it
     */
    public static boolean isSorted(int[] values) {
        for (int i = 1; i < values.length; i++) {
            if (values[i - 1] > values[i]) {
                return false;
            }
        }
        return true;
    }

    /**
     * As {@link #isSorted(Iterable)}, over a {@code long} array.
     *
     * @param values the sequence to inspect
     * @return whether every element is at least the one before it
     */
    public static boolean isSorted(long[] values) {
        for (int i = 1; i < values.length; i++) {
            if (values[i - 1] > values[i]) {
                return false;
            }
        }
        return true;
    }

    /**
     * As {@link #isSorted(Iterable)}, over a {@code double} array. The
     * comparison is the primitive {@code <=}, so a {@code NaN} neighbour makes
     * every comparison false and a sequence holding one is not sorted — the
     * host's own answer, not a special case, and the one place this arm
     * diverges from the boxed {@link #isSorted(Iterable)}.
     *
     * @param values the sequence to inspect
     * @return whether every element is at least the one before it
     */
    public static boolean isSorted(double[] values) {
        for (int i = 1; i < values.length; i++) {
            if (!(values[i - 1] <= values[i])) {
                return false;
            }
        }
        return true;
    }

    /**
     * Returns whether {@code values} is in the order a sort with {@code cmp}
     * would produce: {@code Sequences.isSorted(values, Comparator.reverseOrder())}
     * asks whether it is descending.
     *
     * <p>{@code cmp.compare(previous, current)} must not be positive for any
     * neighbouring pair, so equal neighbours are sorted, and an empty or
     * one-element sequence is sorted without {@code cmp} being called. Exits
     * at the first pair out of order. O(n) comparisons, O(1) space.
     *
     * <p>The ordering is the one {@code List.sort(cmp)} and
     * {@code Arrays.sort(values, cmp)} take, so the element type need not be
     * {@code Comparable}: {@code Comparator.comparing(Person::age)} works.
     *
     * @param <T> the element type
     * @param values the sequence to inspect
     * @param cmp the ordering to check against
     * @return whether no element is ordered before the one before it
     */
    public static <T> boolean isSorted(Iterable<? extends T> values, Comparator<? super T> cmp) {
        Objects.requireNonNull(cmp, "cmp");
        Iterator<? extends T> it = values.iterator();
        if (!it.hasNext()) {
            return true;
        }
        T previous = it.next();
        while (it.hasNext()) {
            T current = it.next();
            if (cmp.compare(previous, current) > 0) {
                return false;
            }
            previous = current;
        }
        return true;
    }

    /**
     * As {@link #isSorted(Iterable, Comparator)}, over an object array.
     *
     * @param <T> the element type
     * @param values the sequence to inspect
     * @param cmp the ordering to check against
     * @return whether no element is ordered before the one before it
     */
    public static <T> boolean isSorted(T[] values, Comparator<? super T> cmp) {
        Objects.requireNonNull(cmp, "cmp");
        for (int i = 1; i < values.length; i++) {
            if (cmp.compare(values[i - 1], values[i]) > 0) {
                return false;
            }
        }
        return true;
    }

    /**
     * Returns a new list with each run of <strong>adjacent</strong> elements
     * sharing a key collapsed to the first of the run:
     * {@code Sequences.uniqueBy(records, Record::day)}.
     *
     * <p>Adjacent, not distinct. This is a full deduplication on input already
     * sorted by that key, and on unsorted input it collapses only the
     * neighbours — {@code sort} first if that is not what is wanted. The
     * distinct-by-key spelling is a different operation with a different cost
     * (a hash map, and the <em>last</em> of each group surviving), and the
     * JDK's own {@code Collectors.toMap} or a {@code LinkedHashMap} fold is
     * the honest way to ask for it.
     *
     * <p>Key equality is {@code Objects.equals}, so a null key is a key like
     * any other. O(n) key calls; a new {@code ArrayList} is returned rather
     * than the input being edited, which is what {@code List.removeIf} would
     * force onto a caller holding an immutable list.
     *
     * @param <T> the element type
     * @param <K> the key type
     * @param values the sequence to deduplicate, never modified
     * @param key the key each element is compared by
     * @return a new list holding the first element of each adjacent run
     */
    public static <T, K> List<T> uniqueBy(
            Iterable<? extends T> values, Function<? super T, ? extends K> key) {
        List<T> result = new ArrayList<>();
        K previous = null;
        boolean started = false;
        for (T value : values) {
            K current = key.apply(value);
            if (!started || !Objects.equals(previous, current)) {
                result.add(value);
                previous = current;
                started = true;
            }
        }
        return result;
    }

    /**
     * Returns {@code k} elements of {@code values} chosen at random without
     * replacement, <strong>leaving the input's order alone</strong>:
     * {@code Sequences.sample(deck, 5)}.
     *
     * <p>That is the whole reason this exists. The JDK route is {@code
     * Collections.shuffle} followed by {@code subList(0, k)}, which reorders
     * the caller's data as a side effect and costs O(n) where O(k) is
     * available. This walks a partial Fisher–Yates over a sparse index map, so
     * it touches {@code k} positions and never the rest.
     *
     * <p>Uniform over the subsets of that size. The randomness is the host's
     * own default generator, {@code ThreadLocalRandom}; there is no seeding
     * parameter and this is <strong>not</strong> suitable where
     * unpredictability matters. {@code k == 0} gives an empty list. The
     * returned elements are in the order they were drawn, which is not the
     * input's.
     *
     * @param <T> the element type
     * @param values the sequence to draw from, never modified or reordered
     * @param k how many elements to draw
     * @return a new list of {@code k} elements, drawn without replacement
     * @throws IllegalArgumentException if {@code k} is negative or larger than
     *     the sequence
     */
    public static <T> List<T> sample(List<? extends T> values, int k) {
        int n = values.size();
        if (k < 0 || k > n) {
            throw new IllegalArgumentException(
                    "k must be in [0, " + n + "]: " + k);
        }
        ThreadLocalRandom random = ThreadLocalRandom.current();
        Map<Integer, Integer> moved = new HashMap<>();
        List<T> drawn = new ArrayList<>(k);
        for (int i = 0; i < k; i++) {
            int j = i + random.nextInt(n - i);
            drawn.add(values.get(moved.getOrDefault(j, j)));
            moved.put(j, moved.getOrDefault(i, i));
        }
        return drawn;
    }

    /**
     * Rearranges {@code values} in place so that position {@code k} holds the
     * element a full sort would put there, with nothing greater before it and
     * nothing smaller after it, and returns that element:
     * {@code Sequences.nthElement(values, values.size() / 2)} is the median.
     *
     * <p>The JDK route is {@code Collections.sort} followed by
     * {@code get(k)}, O(n log n) for an O(n) question. This is introselect:
     * quickselect with a median-of-three pivot, falling back to a heapsort of
     * the range still open once the partitioning passes 2 log<sub>2</sub> n
     * levels. O(n) comparisons on average, O(n log n) in the worst case.
     *
     * <p>The elements on either side of {@code k} are in no particular order,
     * which is what makes this cheaper than a sort, and equal elements keep no
     * relative order. Ordering is the element type's own {@code compareTo}.
     * A {@code RandomAccess} list is rearranged through {@code get} and
     * {@code set} with O(1) extra space; any other list is copied to an array
     * and written back, as {@code List.sort} does.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the list to rearrange; must support {@code set}
     * @param k the position to settle, in {@code [0, values.size())}
     * @return the element now at position {@code k}
     * @throws IndexOutOfBoundsException if {@code k} is outside
     *     {@code [0, values.size())}
     */
    public static <T extends Comparable<? super T>> T nthElement(List<T> values, int k) {
        int n = values.size();
        Objects.checkIndex(k, n);
        if (values instanceof RandomAccess) {
            select(new Slots() {
                @Override
                public int compare(int i, int j) {
                    return values.get(i).compareTo(values.get(j));
                }

                @Override
                public void swap(int i, int j) {
                    values.set(i, values.set(j, values.get(i)));
                }
            }, n, k);
            return values.get(k);
        }
        @SuppressWarnings("unchecked")
        T[] copy = (T[]) values.toArray(new Comparable<?>[0]);
        select(new Slots() {
            @Override
            public int compare(int i, int j) {
                return copy[i].compareTo(copy[j]);
            }

            @Override
            public void swap(int i, int j) {
                T held = copy[i];
                copy[i] = copy[j];
                copy[j] = held;
            }
        }, n, k);
        ListIterator<T> it = values.listIterator();
        for (T value : copy) {
            it.next();
            it.set(value);
        }
        return copy[k];
    }

    /**
     * As {@link #nthElement(List, int)}, over an {@code int} array — the
     * shape {@code Reader.readLnInts()} produces.
     *
     * @param values the array to rearrange
     * @param k the position to settle, in {@code [0, values.length)}
     * @return the element now at position {@code k}
     * @throws IndexOutOfBoundsException if {@code k} is outside
     *     {@code [0, values.length)}
     */
    public static int nthElement(int[] values, int k) {
        Objects.checkIndex(k, values.length);
        select(new Slots() {
            @Override
            public int compare(int i, int j) {
                return Integer.compare(values[i], values[j]);
            }

            @Override
            public void swap(int i, int j) {
                int held = values[i];
                values[i] = values[j];
                values[j] = held;
            }
        }, values.length, k);
        return values[k];
    }

    /**
     * As {@link #nthElement(List, int)}, over a {@code long} array.
     *
     * @param values the array to rearrange
     * @param k the position to settle, in {@code [0, values.length)}
     * @return the element now at position {@code k}
     * @throws IndexOutOfBoundsException if {@code k} is outside
     *     {@code [0, values.length)}
     */
    public static long nthElement(long[] values, int k) {
        Objects.checkIndex(k, values.length);
        select(new Slots() {
            @Override
            public int compare(int i, int j) {
                return Long.compare(values[i], values[j]);
            }

            @Override
            public void swap(int i, int j) {
                long held = values[i];
                values[i] = values[j];
                values[j] = held;
            }
        }, values.length, k);
        return values[k];
    }

    /**
     * As {@link #nthElement(List, int)}, over a {@code double} array.
     *
     * <p>Ordered by {@code Double.compare}, the total order
     * {@code Arrays.sort(double[])} uses: {@code -0.0} before {@code 0.0} and
     * {@code NaN} after every other value. So position {@code k} holds what
     * {@code Arrays.sort} would put there, even with a {@code NaN} in the
     * array.
     *
     * @param values the array to rearrange
     * @param k the position to settle, in {@code [0, values.length)}
     * @return the element now at position {@code k}
     * @throws IndexOutOfBoundsException if {@code k} is outside
     *     {@code [0, values.length)}
     */
    public static double nthElement(double[] values, int k) {
        Objects.checkIndex(k, values.length);
        select(new Slots() {
            @Override
            public int compare(int i, int j) {
                return Double.compare(values[i], values[j]);
            }

            @Override
            public void swap(int i, int j) {
                double held = values[i];
                values[i] = values[j];
                values[j] = held;
            }
        }, values.length, k);
        return values[k];
    }

    /**
     * Returns the two lists, each <strong>already sorted ascending</strong>,
     * merged into one new sorted list in linear time:
     * {@code Sequences.merge(a, b)}.
     *
     * <p>The JDK route is {@code Stream.concat(a.stream(), b.stream())
     * .sorted()}, which sorts again from scratch, O((n + m) log (n + m)) for
     * an O(n + m) job; {@code Collections} has no merge.
     *
     * <p>Stable: of two equal elements the one from {@code a} comes first, as
     * {@code std::merge} does, so {@code a} and {@code b} may be two halves
     * of one stably sorted list. Ordering is the element type's own
     * {@code compareTo}. If either list is not sorted the result is in an
     * unspecified order, never an exception. Each list is walked once by its
     * iterator, so a {@code LinkedList} costs no more than an
     * {@code ArrayList}. Neither input is modified. O(n + m) comparisons;
     * the result is a new {@code ArrayList} of {@code n + m} elements.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param a the first sorted list, never modified
     * @param b the second sorted list, never modified
     * @return a new list holding every element of both, in ascending order
     */
    public static <T extends Comparable<? super T>> List<T> merge(
            List<? extends T> a, List<? extends T> b) {
        List<T> merged = new ArrayList<>(a.size() + b.size());
        Iterator<? extends T> left = a.iterator();
        Iterator<? extends T> right = b.iterator();
        if (!left.hasNext()) {
            right.forEachRemaining(merged::add);
            return merged;
        }
        if (!right.hasNext()) {
            left.forEachRemaining(merged::add);
            return merged;
        }
        T x = left.next();
        T y = right.next();
        while (true) {
            if (y.compareTo(x) < 0) {
                merged.add(y);
                if (!right.hasNext()) {
                    merged.add(x);
                    left.forEachRemaining(merged::add);
                    return merged;
                }
                y = right.next();
            } else {
                merged.add(x);
                if (!left.hasNext()) {
                    merged.add(y);
                    right.forEachRemaining(merged::add);
                    return merged;
                }
                x = left.next();
            }
        }
    }

    /**
     * As {@link #merge(List, List)}, over two {@code int} arrays — the shape
     * {@code Reader.readLnInts()} produces. Equal elements are
     * indistinguishable here, so stability is moot. Returns a new array of
     * {@code a.length + b.length}.
     *
     * @param a the first sorted array, never modified
     * @param b the second sorted array, never modified
     * @return a new array holding every element of both, in ascending order
     */
    public static int[] merge(int[] a, int[] b) {
        int[] merged = new int[a.length + b.length];
        int i = 0;
        int j = 0;
        int k = 0;
        while (i < a.length && j < b.length) {
            merged[k++] = b[j] < a[i] ? b[j++] : a[i++];
        }
        System.arraycopy(a, i, merged, k, a.length - i);
        System.arraycopy(b, j, merged, k + a.length - i, b.length - j);
        return merged;
    }

    /**
     * As {@link #merge(List, List)}, over two {@code long} arrays.
     *
     * @param a the first sorted array, never modified
     * @param b the second sorted array, never modified
     * @return a new array holding every element of both, in ascending order
     */
    public static long[] merge(long[] a, long[] b) {
        long[] merged = new long[a.length + b.length];
        int i = 0;
        int j = 0;
        int k = 0;
        while (i < a.length && j < b.length) {
            merged[k++] = b[j] < a[i] ? b[j++] : a[i++];
        }
        System.arraycopy(a, i, merged, k, a.length - i);
        System.arraycopy(b, j, merged, k + a.length - i, b.length - j);
        return merged;
    }

    /**
     * As {@link #merge(List, List)}, over two {@code double} arrays.
     *
     * <p>Ordered by {@code Double.compare}, the total order
     * {@code Arrays.sort(double[])} sorts by — {@code -0.0} before
     * {@code 0.0}, {@code NaN} after every other value — so two arrays sorted
     * by {@code Arrays.sort} merge correctly even with a {@code NaN} in them,
     * which the primitive {@code <} would not do.
     *
     * @param a the first sorted array, never modified
     * @param b the second sorted array, never modified
     * @return a new array holding every element of both, in ascending order
     */
    public static double[] merge(double[] a, double[] b) {
        double[] merged = new double[a.length + b.length];
        int i = 0;
        int j = 0;
        int k = 0;
        while (i < a.length && j < b.length) {
            merged[k++] = Double.compare(b[j], a[i]) < 0 ? b[j++] : a[i++];
        }
        System.arraycopy(a, i, merged, k, a.length - i);
        System.arraycopy(b, j, merged, k + a.length - i, b.length - j);
        return merged;
    }

    /**
     * Returns the {@code k} smallest elements of {@code values} in ascending
     * order, as a new list: {@code Sequences.smallest(scores, 3)}.
     *
     * <p>The JDK route sorts the whole list and keeps a prefix —
     * {@code values.stream().sorted().limit(k)} — O(n log n) where the
     * question needs O(n + k log k). This copies the list, runs
     * {@link #nthElement(List, int)} on the copy at {@code k}, which leaves
     * the {@code k} smallest in front, and sorts only those.
     *
     * <p>{@code k >= values.size()} gives every element, sorted — Python's
     * {@code heapq.nsmallest} answer, not an error — and {@code k == 0} an
     * empty list. Which of several equal elements at the boundary is kept is
     * unspecified. Ordering is the element type's own {@code compareTo}.
     * {@code values} is never modified. O(n + k log k) comparisons on
     * average; O(n) space for the copy.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new list of the {@code min(k, n)} smallest, ascending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static <T extends Comparable<? super T>> List<T> smallest(
            List<? extends T> values, int k) {
        checkCount(k);
        List<T> copy = new ArrayList<>(values);
        int n = copy.size();
        if (k == 0) {
            return new ArrayList<>();
        }
        if (k < n) {
            nthElement(copy, k);
            copy.subList(k, n).clear();
        }
        copy.sort(null);
        return copy;
    }

    /**
     * As {@link #smallest(List, int)}, over an {@code int} array.
     *
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new array of the {@code min(k, n)} smallest, ascending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static int[] smallest(int[] values, int k) {
        checkCount(k);
        int n = values.length;
        if (k == 0) {
            return new int[0];
        }
        int[] copy = values.clone();
        if (k < n) {
            nthElement(copy, k);
        }
        int[] kept = Arrays.copyOf(copy, Math.min(k, n));
        Arrays.sort(kept);
        return kept;
    }

    /**
     * As {@link #smallest(List, int)}, over a {@code long} array.
     *
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new array of the {@code min(k, n)} smallest, ascending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static long[] smallest(long[] values, int k) {
        checkCount(k);
        int n = values.length;
        if (k == 0) {
            return new long[0];
        }
        long[] copy = values.clone();
        if (k < n) {
            nthElement(copy, k);
        }
        long[] kept = Arrays.copyOf(copy, Math.min(k, n));
        Arrays.sort(kept);
        return kept;
    }

    /**
     * As {@link #smallest(List, int)}, over a {@code double} array, ordered
     * by {@code Double.compare} as {@link #nthElement(double[], int)} and
     * {@code Arrays.sort} are: a {@code NaN} counts as the largest value and
     * {@code -0.0} as smaller than {@code 0.0}.
     *
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new array of the {@code min(k, n)} smallest, ascending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static double[] smallest(double[] values, int k) {
        checkCount(k);
        int n = values.length;
        if (k == 0) {
            return new double[0];
        }
        double[] copy = values.clone();
        if (k < n) {
            nthElement(copy, k);
        }
        double[] kept = Arrays.copyOf(copy, Math.min(k, n));
        Arrays.sort(kept);
        return kept;
    }

    /**
     * Returns the {@code k} largest elements of {@code values} in
     * <strong>descending</strong> order, as a new list:
     * {@code Sequences.largest(scores, 3)} is the podium, first place first.
     *
     * <p>The mirror of {@link #smallest(List, int)}, with the same contract:
     * {@link #nthElement(List, int)} on a copy at {@code n - k}, then a sort
     * of the {@code k} behind it. {@code k >= values.size()} gives every
     * element, descending, and {@code k == 0} an empty list; which of several
     * equal elements at the boundary is kept is unspecified. {@code values}
     * is never modified. O(n + k log k) comparisons on average; O(n) space.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new list of the {@code min(k, n)} largest, descending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static <T extends Comparable<? super T>> List<T> largest(
            List<? extends T> values, int k) {
        checkCount(k);
        List<T> copy = new ArrayList<>(values);
        int n = copy.size();
        if (k == 0) {
            return new ArrayList<>();
        }
        if (k < n) {
            nthElement(copy, n - k);
            copy.subList(0, n - k).clear();
        }
        copy.sort(Comparator.reverseOrder());
        return copy;
    }

    /**
     * As {@link #largest(List, int)}, over an {@code int} array.
     *
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new array of the {@code min(k, n)} largest, descending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static int[] largest(int[] values, int k) {
        checkCount(k);
        int n = values.length;
        if (k == 0) {
            return new int[0];
        }
        int[] copy = values.clone();
        int from = Math.max(n - k, 0);
        if (from > 0) {
            nthElement(copy, from);
        }
        int[] kept = Arrays.copyOfRange(copy, from, n);
        Arrays.sort(kept);
        for (int i = 0, j = kept.length - 1; i < j; i++, j--) {
            int held = kept[i];
            kept[i] = kept[j];
            kept[j] = held;
        }
        return kept;
    }

    /**
     * As {@link #largest(List, int)}, over a {@code long} array.
     *
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new array of the {@code min(k, n)} largest, descending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static long[] largest(long[] values, int k) {
        checkCount(k);
        int n = values.length;
        if (k == 0) {
            return new long[0];
        }
        long[] copy = values.clone();
        int from = Math.max(n - k, 0);
        if (from > 0) {
            nthElement(copy, from);
        }
        long[] kept = Arrays.copyOfRange(copy, from, n);
        Arrays.sort(kept);
        for (int i = 0, j = kept.length - 1; i < j; i++, j--) {
            long held = kept[i];
            kept[i] = kept[j];
            kept[j] = held;
        }
        return kept;
    }

    /**
     * As {@link #largest(List, int)}, over a {@code double} array, ordered by
     * {@code Double.compare} as {@link #smallest(double[], int)} is: a
     * {@code NaN} is the largest value there is and comes first.
     *
     * @param values the elements to choose from, never modified
     * @param k how many to keep, at least {@code 0}
     * @return a new array of the {@code min(k, n)} largest, descending
     * @throws IllegalArgumentException if {@code k} is negative
     */
    public static double[] largest(double[] values, int k) {
        checkCount(k);
        int n = values.length;
        if (k == 0) {
            return new double[0];
        }
        double[] copy = values.clone();
        int from = Math.max(n - k, 0);
        if (from > 0) {
            nthElement(copy, from);
        }
        double[] kept = Arrays.copyOfRange(copy, from, n);
        Arrays.sort(kept);
        for (int i = 0, j = kept.length - 1; i < j; i++, j--) {
            double held = kept[i];
            kept[i] = kept[j];
            kept[j] = held;
        }
        return kept;
    }

    private static void checkCount(int k) {
        if (k < 0) {
            throw new IllegalArgumentException("k must be at least 0: " + k);
        }
    }

    /**
     * Returns {@code values} cut into its <strong>runs</strong>: consecutive
     * elements stay in one run while {@code same} holds for each
     * neighbouring pair, so {@code 1 1 2 3 3} with {@code Objects::equals}
     * gives {@code [[1, 1], [2], [3, 3]]}:
     * {@code Sequences.chunkBy(values, (a, b) -> a % 2 == b % 2)}.
     *
     * <p>The predicate is <strong>binary</strong>, on two neighbours, as
     * Rust's and C++'s {@code chunk_by} take it; a key is the common case,
     * {@code (a, b) -> key(a) == key(b)}. It is called {@code n - 1} times,
     * as {@code same.test(previous, current)}, and never on an empty or
     * one-element sequence. This is the run-by-run counterpart of a grouping
     * by key, which gathers equal keys across the whole sequence.
     *
     * <p>The JDK has no spelling: the loop keeps a list of runs, looks up the
     * last one, opens a new run when the neighbour differs, and is the
     * easiest place to drop the final run. Each run is a new
     * {@code ArrayList}, in the input's order. An empty {@code values} gives
     * an empty list. O(n).
     *
     * @param <T> the element type
     * @param values the sequence to cut, walked once and never modified
     * @param same whether two neighbours belong to the same run
     * @return a new list of the runs, each a new list
     */
    public static <T> List<List<T>> chunkBy(
            Iterable<? extends T> values, BiPredicate<? super T, ? super T> same) {
        Objects.requireNonNull(same, "same");
        List<List<T>> runs = new ArrayList<>();
        List<T> run = null;
        T previous = null;
        for (T value : values) {
            if (run == null || !same.test(previous, value)) {
                run = new ArrayList<>();
                runs.add(run);
            }
            run.add(value);
            previous = value;
        }
        return runs;
    }

    /**
     * Two elements side by side, as {@link #zipLongest(Iterable, Iterable,
     * Object)} pairs them. Either may be {@code null}, where a sequence held
     * one or the fill is one.
     *
     * @param <T> the element type
     * @param first the element from the first sequence, or the fill
     * @param second the element from the second sequence, or the fill
     */
    public record Pair<T>(T first, T second) {
    }

    /**
     * Returns {@code a} and {@code b} paired element by element
     * <strong>until the longer one ends</strong>, the shorter side filled
     * with {@code fill}: {@code Sequences.zipLongest(a, b, 0)}.
     *
     * <p>The JDK has no zip at all, and its loop for this one runs an index
     * to the longer length with a bounds check on each side. One element type
     * {@code T} for both sides and the fill, so each pair is a
     * {@link Pair} whose {@code first()} and {@code second()} read the same
     * type. Both sequences empty give an empty list. Each is walked once by
     * its iterator and never modified. O(max(n, m)).
     *
     * @param <T> the element type of both sequences and the fill
     * @param a the first sequence
     * @param b the second sequence
     * @param fill what stands in for an element of the shorter sequence
     * @return a new list of {@code max(n, m)} pairs
     */
    public static <T> List<Pair<T>> zipLongest(
            Iterable<? extends T> a, Iterable<? extends T> b, T fill) {
        List<Pair<T>> pairs = new ArrayList<>();
        Iterator<? extends T> left = a.iterator();
        Iterator<? extends T> right = b.iterator();
        while (left.hasNext() || right.hasNext()) {
            T x = left.hasNext() ? left.next() : fill;
            T y = right.hasNext() ? right.next() : fill;
            pairs.add(new Pair<>(x, y));
        }
        return pairs;
    }

    // The positions of one sequence, compared and swapped by index, so the
    // four nthElement arms share one introselect. compare must be a total
    // order: the partition's scans rely on it to stop inside the range.
    private interface Slots {
        int compare(int i, int j);

        void swap(int i, int j);
    }

    private static final int SMALL_RANGE = 16;

    // Introselect over [0, n), settling position k (0 <= k < n).
    private static void select(Slots slots, int n, int k) {
        int lo = 0;
        int hi = n - 1;
        int depth = 2 * (31 - Integer.numberOfLeadingZeros(n));
        while (hi > lo) {
            if (hi - lo < SMALL_RANGE) {
                insertionSort(slots, lo, hi);
                return;
            }
            if (depth-- == 0) {
                heapSort(slots, lo, hi);
                return;
            }
            // Median of three: order lo, mid and hi, then move the median to
            // lo as the pivot. hi now holds something no smaller than the
            // pivot, which stops the left scan inside the range.
            int mid = lo + (hi - lo) / 2;
            if (slots.compare(mid, lo) < 0) {
                slots.swap(mid, lo);
            }
            if (slots.compare(hi, mid) < 0) {
                slots.swap(hi, mid);
                if (slots.compare(mid, lo) < 0) {
                    slots.swap(mid, lo);
                }
            }
            slots.swap(lo, mid);
            // Hoare partition against the pivot at lo. Both scans stop on an
            // element equal to the pivot, so a run of duplicates splits down
            // the middle instead of degrading to quadratic.
            int i = lo + 1;
            int j = hi;
            while (true) {
                while (slots.compare(i, lo) < 0) {
                    i++;
                }
                while (slots.compare(j, lo) > 0) {
                    j--;
                }
                if (i >= j) {
                    break;
                }
                slots.swap(i, j);
                i++;
                j--;
            }
            slots.swap(lo, j);
            if (j == k) {
                return;
            }
            if (k < j) {
                hi = j - 1;
            } else {
                lo = j + 1;
            }
        }
    }

    private static void insertionSort(Slots slots, int lo, int hi) {
        for (int i = lo + 1; i <= hi; i++) {
            for (int j = i; j > lo && slots.compare(j, j - 1) < 0; j--) {
                slots.swap(j, j - 1);
            }
        }
    }

    private static void heapSort(Slots slots, int lo, int hi) {
        int size = hi - lo + 1;
        for (int root = size / 2 - 1; root >= 0; root--) {
            siftDown(slots, lo, root, size);
        }
        for (int end = size - 1; end > 0; end--) {
            slots.swap(lo, lo + end);
            siftDown(slots, lo, 0, end);
        }
    }

    private static void siftDown(Slots slots, int lo, int root, int size) {
        while (true) {
            int child = 2 * root + 1;
            if (child >= size) {
                return;
            }
            if (child + 1 < size && slots.compare(lo + child + 1, lo + child) > 0) {
                child++;
            }
            if (slots.compare(lo + root, lo + child) >= 0) {
                return;
            }
            slots.swap(lo + root, lo + child);
            root = child;
        }
    }
}
