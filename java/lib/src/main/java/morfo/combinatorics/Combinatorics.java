package morfo.combinatorics;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;
import java.util.NoSuchElementException;
import java.util.Spliterator;
import java.util.Spliterators;
import java.util.stream.Stream;
import java.util.stream.StreamSupport;

/**
 * Enumerating the arrangements of a sequence — the module with the widest gap
 * in the corpus, since the JDK ships none of it. Reads no input — compose it
 * with {@code morfo.io.Reader}. See docs/modules/combinatorics.md.
 *
 * <p>{@link #combinations(List, int)} and {@link #permutations(List, int)}
 * enumerate <strong>by position, not by value</strong>: a repeated element
 * yields repeated selections, and the input's own order is the order the
 * output follows — the input is never sorted. Both are lazy, because the count
 * is {@code C(n, r)} or {@code n!/(n-r)!} and materializing it is what the
 * caller is trying to avoid, and both hand back a <strong>fresh list per
 * item</strong>. A reused scratch buffer would be faster and is what a
 * hand-written enumerator usually does; it is also the shape that makes
 * {@code combinations(v, 2).toList()} come back as N copies of the last
 * selection.
 *
 * <p>{@link #nextPermutation(List)} and {@link #prevPermutation(List)} answer
 * a different question from the generators: they step one arrangement at a
 * time inside a loop the caller already has, in place and allocating nothing,
 * where the generators need the whole enumeration to reach the end.
 */
public final class Combinatorics {

    private Combinatorics() {
    }

    /**
     * Returns a lazy stream of every unordered selection of {@code r}
     * positions of {@code values}, in increasing position order:
     * {@code Combinatorics.combinations(values, 2).forEach(...)}.
     *
     * <p>{@code r == 0} yields exactly one empty selection; {@code r} greater
     * than the size yields nothing, which is an empty stream and not a
     * failure. Duplicates are not eliminated — positions are what is
     * enumerated. Each item is a fresh {@code List}, so collecting them is
     * safe. O(r) time and space per item.
     *
     * <p>The stream reads {@code values} as it goes, so modifying the input
     * while it is being consumed is undefined, as with any lazy view.
     *
     * @param <T> the element type
     * @param values the sequence to select from, never modified
     * @param r how many elements each selection holds
     * @return a lazy stream of fresh lists, one per selection
     * @throws IllegalArgumentException if {@code r} is negative
     */
    public static <T> Stream<List<T>> combinations(List<? extends T> values, int r) {
        requireSize(r);
        return lazy(new CombinationsIterator<>(values, r));
    }

    /**
     * Returns a lazy stream of every ordered selection of {@code r} positions
     * of {@code values}: {@code Combinatorics.permutations(values, 3)}.
     *
     * <p>Same contract as {@link #combinations(List, int)} in every other
     * respect — by position, lazily, a fresh list per item, one empty
     * selection for {@code r == 0}, nothing for {@code r} above the size. The
     * order is the one {@code itertools.permutations} produces, which is
     * lexicographic in the input's positions.
     *
     * @param <T> the element type
     * @param values the sequence to select from, never modified
     * @param r how many elements each selection holds
     * @return a lazy stream of fresh lists, one per selection
     * @throws IllegalArgumentException if {@code r} is negative
     */
    public static <T> Stream<List<T>> permutations(List<? extends T> values, int r) {
        requireSize(r);
        return lazy(new PermutationsIterator<>(values, r));
    }

    /**
     * Returns every full ordering of {@code values} — {@link
     * #permutations(List, int)} with {@code r} defaulted to the size, the way
     * the hosts that allow the default read it.
     *
     * @param <T> the element type
     * @param values the sequence to arrange, never modified
     * @return a lazy stream of fresh lists, one per ordering
     */
    public static <T> Stream<List<T>> permutations(List<? extends T> values) {
        return permutations(values, values.size());
    }

    /**
     * Rearranges {@code values} in place into the next arrangement in
     * lexicographic order, and reports whether there was one:
     * {@code do { ... } while (Combinatorics.nextPermutation(values));}
     *
     * <p>When there is not — a sequence already in descending order — the
     * sequence is left <strong>wrapped around</strong> to ascending and the
     * answer is {@code false}, which is what makes the loop above visit every
     * arrangement exactly once and then stop. An empty or one-element sequence
     * has no next arrangement either: {@code false}, and the input is left
     * alone. Duplicates are handled, each distinct arrangement being walked
     * once.
     *
     * <p>Ordering is the element type's own {@code compareTo}; a comparator
     * arm is not offered. Amortized O(1) swaps per call, O(n) worst case, no
     * allocation.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence to advance, modified in place
     * @return whether an arrangement after this one existed
     */
    public static <T extends Comparable<? super T>> boolean nextPermutation(List<T> values) {
        int n = values.size();
        if (n < 2) {
            return false;
        }
        int i = n - 2;
        while (i >= 0 && values.get(i).compareTo(values.get(i + 1)) >= 0) {
            i--;
        }
        if (i < 0) {
            Collections.reverse(values);
            return false;
        }
        int j = n - 1;
        while (values.get(j).compareTo(values.get(i)) <= 0) {
            j--;
        }
        Collections.swap(values, i, j);
        Collections.reverse(values.subList(i + 1, n));
        return true;
    }

    /**
     * Rearranges {@code values} in place into the previous arrangement in
     * lexicographic order, and reports whether there was one — the mirror of
     * {@link #nextPermutation(List)}.
     *
     * <p>When there is not — a sequence already in ascending order — the
     * sequence is left wrapped around to descending and the answer is
     * {@code false}. Same contract otherwise.
     *
     * @param <T> the element type, ordered by its own {@code compareTo}
     * @param values the sequence to step back, modified in place
     * @return whether an arrangement before this one existed
     */
    public static <T extends Comparable<? super T>> boolean prevPermutation(List<T> values) {
        int n = values.size();
        if (n < 2) {
            return false;
        }
        int i = n - 2;
        while (i >= 0 && values.get(i).compareTo(values.get(i + 1)) <= 0) {
            i--;
        }
        if (i < 0) {
            Collections.reverse(values);
            return false;
        }
        int j = n - 1;
        while (values.get(j).compareTo(values.get(i)) >= 0) {
            j--;
        }
        Collections.swap(values, i, j);
        Collections.reverse(values.subList(i + 1, n));
        return true;
    }

    private static void requireSize(int r) {
        if (r < 0) {
            throw new IllegalArgumentException("r must not be negative: " + r);
        }
    }

    private static <T> Stream<List<T>> lazy(Iterator<List<T>> items) {
        return StreamSupport.stream(
                Spliterators.spliteratorUnknownSize(
                        items,
                        Spliterator.ORDERED | Spliterator.NONNULL | Spliterator.IMMUTABLE),
                false);
    }

    private static <T> List<T> select(List<? extends T> values, int[] indices, int r) {
        List<T> item = new ArrayList<>(r);
        for (int i = 0; i < r; i++) {
            item.add(values.get(indices[i]));
        }
        return item;
    }

    private static final class CombinationsIterator<T> implements Iterator<List<T>> {

        private final List<? extends T> values;
        private final int n;
        private final int r;
        private final int[] indices;
        private boolean hasNext;

        CombinationsIterator(List<? extends T> values, int r) {
            this.values = values;
            this.n = values.size();
            this.r = r;
            this.hasNext = r <= n;
            this.indices = new int[hasNext ? r : 0];
            for (int i = 0; i < indices.length; i++) {
                indices[i] = i;
            }
        }

        @Override
        public boolean hasNext() {
            return hasNext;
        }

        @Override
        public List<T> next() {
            if (!hasNext) {
                throw new NoSuchElementException();
            }
            List<T> item = select(values, indices, r);
            advance();
            return item;
        }

        private void advance() {
            int i = r - 1;
            while (i >= 0 && indices[i] == i + n - r) {
                i--;
            }
            if (i < 0) {
                hasNext = false;
                return;
            }
            indices[i]++;
            for (int j = i + 1; j < r; j++) {
                indices[j] = indices[j - 1] + 1;
            }
        }
    }

    private static final class PermutationsIterator<T> implements Iterator<List<T>> {

        private final List<? extends T> values;
        private final int n;
        private final int r;
        private final int[] indices;
        private final int[] cycles;
        private boolean hasNext;

        PermutationsIterator(List<? extends T> values, int r) {
            this.values = values;
            this.n = values.size();
            this.r = r;
            this.hasNext = r <= n;
            this.indices = new int[hasNext ? n : 0];
            this.cycles = new int[hasNext ? r : 0];
            for (int i = 0; i < indices.length; i++) {
                indices[i] = i;
            }
            for (int i = 0; i < cycles.length; i++) {
                cycles[i] = n - i;
            }
        }

        @Override
        public boolean hasNext() {
            return hasNext;
        }

        @Override
        public List<T> next() {
            if (!hasNext) {
                throw new NoSuchElementException();
            }
            List<T> item = select(values, indices, r);
            advance();
            return item;
        }

        private void advance() {
            if (n == 0) {
                hasNext = false;
                return;
            }
            for (int i = r - 1; i >= 0; i--) {
                cycles[i]--;
                if (cycles[i] == 0) {
                    int head = indices[i];
                    for (int j = i; j < n - 1; j++) {
                        indices[j] = indices[j + 1];
                    }
                    indices[n - 1] = head;
                    cycles[i] = n - i;
                } else {
                    int j = n - cycles[i];
                    int swap = indices[i];
                    indices[i] = indices[j];
                    indices[j] = swap;
                    return;
                }
            }
            hasNext = false;
        }
    }
}
