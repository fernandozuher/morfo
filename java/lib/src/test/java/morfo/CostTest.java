package morfo;

import static morfo.TestSupport.Counted;
import static morfo.TestSupport.CountingList;
import static morfo.TestSupport.Tally;
import static morfo.TestSupport.Virtual;
import static morfo.TestSupport.allocated;
import static morfo.TestSupport.boxed;
import static morfo.TestSupport.counted;
import static morfo.TestSupport.once;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.LinkedList;
import java.util.List;
import java.util.Random;
import java.util.Set;
import java.util.function.BiFunction;
import java.util.stream.IntStream;
import java.util.stream.Stream;
import morfo.collections.ReduceMany;
import morfo.collections.Sequences;
import morfo.combinatorics.Combinatorics;
import morfo.math.MinMax;
import morfo.search.Search;
import morfo.sets.Sets;
import morfo.strings.Strings;
import org.junit.jupiter.api.Test;

/**
 * Each cost a Concern row states that applies to Java: comparisons, key and predicate calls,
 * element reads and allocated bytes, at n and 2n. Nothing here reads a clock.
 */
class CostTest {

    private static final int N = 1 << 12;

    private static long log2(long n) {
        return 63 - Long.numberOfLeadingZeros(n);
    }

    private static int[] shuffled(int n, long seed) {
        List<Integer> values = new ArrayList<>(boxed(IntStream.range(0, n).toArray()));
        Collections.shuffle(values, new Random(seed));
        return values.stream().mapToInt(Integer::intValue).toArray();
    }

    private static int[] ascending(int n) {
        return IntStream.range(0, n).toArray();
    }

    // ------------------------------------------------------------ reduce_many

    @Test
    void reduceManyCallsEachOperationOncePerElementInOneTraversal() {
        for (int n : new int[] {N, 2 * N}) {
            long[] a = new long[1];
            long[] b = new long[1];
            long[] c = new long[1];
            BiFunction<Integer, Integer, Integer> opA = (acc, x) -> {
                a[0]++;
                return acc;
            };
            BiFunction<Integer, Integer, Integer> opB = (acc, x) -> {
                b[0]++;
                return acc;
            };
            BiFunction<Integer, Integer, Integer> opC = (acc, x) -> {
                c[0]++;
                return acc;
            };
            int[] traversals = new int[1];
            Stream<Integer> source = IntStream.range(0, n).boxed().peek(x -> traversals[0]++);
            ReduceMany.of(source, opA, 0, opB, 0, opC, 0);
            assertEquals(n, a[0]);
            assertEquals(n, b[0]);
            assertEquals(n, c[0]);
            assertEquals(n, traversals[0], "one traversal");
        }
    }

    // ------------------------------------------------------------- is_sorted

    @Test
    void isSortedComparesEachNeighbourOnce() {
        for (int n : new int[] {N, 2 * N}) {
            Tally tally = new Tally();
            Sequences.isSorted(counted(tally, ascending(n)));
            assertEquals(n - 1, tally.comparisons, "iterable");

            tally = new Tally();
            Sequences.isSorted(counted(tally, ascending(n)).toArray(new Counted[0]));
            assertEquals(n - 1, tally.comparisons, "array");

            long[] calls = new long[1];
            Sequences.isSorted(boxed(ascending(n)), (Integer x, Integer y) -> {
                calls[0]++;
                return Integer.compare(x, y);
            });
            assertEquals(n - 1, calls[0], "comparator");

            calls[0] = 0;
            Sequences.isSorted(boxed(ascending(n)).toArray(new Integer[0]), (Integer x, Integer y) -> {
                calls[0]++;
                return Integer.compare(x, y);
            });
            assertEquals(n - 1, calls[0], "array and comparator");
        }
    }

    @Test
    void isSortedExitsAtTheFirstPairOutOfOrder() {
        for (int at : new int[] {1, 5, N - 1}) {
            int[] v = ascending(N);
            v[at] = -1; // the pair (at - 1, at) is out of order
            Tally tally = new Tally();
            Sequences.isSorted(counted(tally, v));
            assertEquals(at, tally.comparisons, "iterable, at " + at);

            tally = new Tally();
            Sequences.isSorted(counted(tally, v).toArray(new Counted[0]));
            assertEquals(at, tally.comparisons, "array, at " + at);

            long[] calls = new long[1];
            Sequences.isSorted(boxed(v), (Integer x, Integer y) -> {
                calls[0]++;
                return Integer.compare(x, y);
            });
            assertEquals(at, calls[0], "comparator, at " + at);

            calls[0] = 0;
            Sequences.isSorted(boxed(v).toArray(new Integer[0]), (Integer x, Integer y) -> {
                calls[0]++;
                return Integer.compare(x, y);
            });
            assertEquals(at, calls[0], "array and comparator, at " + at);
        }
    }

    @Test
    void isSortedAllocatesNothingOverAnArray() {
        int[] ints = ascending(N);
        long[] longs = TestSupport.toLongs(ints);
        double[] doubles = TestSupport.toDoubles(ints);
        Integer[] objects = boxed(ints).toArray(new Integer[0]);
        assertEquals(0, allocated(() -> Sequences.isSorted(ints)));
        assertEquals(0, allocated(() -> Sequences.isSorted(longs)));
        assertEquals(0, allocated(() -> Sequences.isSorted(doubles)));
        assertEquals(0, allocated(() -> Sequences.isSorted(objects)));
    }

    // ------------------------------------------------------------- unique_by

    @Test
    void uniqueByCallsTheKeyOncePerElement() {
        for (int n : new int[] {N, 2 * N}) {
            long[] calls = new long[1];
            Sequences.uniqueBy(boxed(ascending(n)), x -> {
                calls[0]++;
                return x;
            });
            assertEquals(n, calls[0]);
        }
    }

    // ---------------------------------------------------------------- sample

    @Test
    void sampleTouchesKPositionsOfAnyList() {
        Virtual huge = new Virtual(1 << 30);
        for (int k : new int[] {1000, 2000}) {
            huge.gets = 0;
            assertEquals(k, Sequences.sample(huge, k).size());
            assertEquals(k, huge.gets, "exactly the drawn positions");
        }
    }

    @Test
    void sampleSpaceFollowsKAndNotTheLengthOfTheList() {
        Virtual huge = new Virtual(1 << 30);
        Virtual small = new Virtual(1 << 11);
        long onHuge = allocated(() -> Sequences.sample(huge, 1024));
        long onSmall = allocated(() -> Sequences.sample(small, 1024));
        assertTrue(onHuge < 200L * 1024, "O(k) space: " + onHuge);
        assertTrue(onHuge < onSmall * 2, "a list a million times longer costs the same: " + onHuge + " vs " + onSmall);
    }

    // ------------------------------------------------------------ nth_element

    private static long comparisonsToSelect(int[] values, int k) {
        Tally tally = new Tally();
        List<Counted> items = counted(tally, values);
        Sequences.nthElement(items, k);
        return tally.comparisons;
    }

    @Test
    void nthElementIsLinearOnAverage() {
        long previous = 0;
        for (int n : new int[] {N, 2 * N, 4 * N}) {
            long total = 0;
            int rounds = 20;
            for (int round = 0; round < rounds; round++) {
                total += comparisonsToSelect(shuffled(n, 0x5EED8L + round + n), n / 2);
            }
            long mean = total / rounds;
            assertTrue(mean < 6L * n, "mean " + mean + " comparisons for n=" + n);
            if (previous != 0) {
                double ratio = (double) mean / previous;
                assertTrue(ratio > 1.4 && ratio < 2.8, "doubling n multiplies the work by " + ratio);
            }
            previous = mean;
        }
    }

    @Test
    void nthElementIsLinearOnSortedShapes() {
        for (int n : new int[] {N, 2 * N}) {
            int[] equal = new int[n];
            int[] descending = new int[n];
            Arrays.setAll(descending, i -> n - i);
            for (int[] shape : new int[][] {ascending(n), descending, equal}) {
                for (int k : new int[] {0, n / 2, n - 1}) {
                    long c = comparisonsToSelect(shape, k);
                    assertTrue(c < 8L * n, c + " comparisons for n=" + n + ", k=" + k);
                }
            }
        }
    }

    @Test
    void nthElementOnAnOrganPipeStaysWithinTheWorstCase() {
        // Median-of-three's known bad shape: it may fall back to the heapsort, and must stay O(n log n).
        for (int n : new int[] {N, 2 * N}) {
            int[] organPipe = new int[n];
            Arrays.setAll(organPipe, i -> Math.min(i, n - i));
            for (int k : new int[] {0, n / 2, n - 1}) {
                long c = comparisonsToSelect(organPipe, k);
                assertTrue(c < 6L * n * log2(n), c + " comparisons for n=" + n + ", k=" + k);
            }
        }
    }

    /** McIlroy's adversary: every comparison is answered so that the pivot is always bad. */
    private static final class Adversary {
        final int[] value;
        final int gas;
        int solid;
        int candidate;
        long comparisons;

        Adversary(int n) {
            value = new int[n];
            gas = n;
            Arrays.fill(value, gas);
        }

        int compare(int x, int y) {
            comparisons++;
            if (value[x] == gas && value[y] == gas) {
                if (x == candidate) {
                    value[x] = solid++;
                } else {
                    value[y] = solid++;
                }
            }
            if (value[x] == gas) {
                candidate = x;
            } else if (value[y] == gas) {
                candidate = y;
            }
            return Integer.compare(value[x], value[y]);
        }

        final class Item implements Comparable<Item> {
            final int id;

            Item(int id) {
                this.id = id;
            }

            @Override
            public int compareTo(Item other) {
                return compare(id, other.id);
            }
        }

        List<Item> items() {
            List<Item> out = new ArrayList<>(value.length);
            for (int i = 0; i < value.length; i++) {
                out.add(new Item(i));
            }
            return out;
        }
    }

    @Test
    void nthElementWorstCaseIsBoundedByTheFallback() {
        long previous = 0;
        for (int n : new int[] {N, 2 * N, 4 * N}) {
            Adversary adversary = new Adversary(n);
            Sequences.nthElement(adversary.items(), n / 2);
            // At most 2 log2 n partitions of about n comparisons each, then a heapsort: the
            // bound the doc states, and far below the n*n/8 a plain quickselect is driven to.
            long bound = 6 * n * log2(n);
            assertTrue(adversary.comparisons < bound, adversary.comparisons + " comparisons for n=" + n);
            assertTrue(adversary.comparisons < (long) n * n / 8, "not quadratic");
            if (previous != 0) {
                double ratio = (double) adversary.comparisons / previous;
                assertTrue(ratio < 3.0, "doubling n multiplies the work by " + ratio);
            }
            previous = adversary.comparisons;
        }
    }

    @Test
    void nthElementArraysKeepTheirExtraSpaceConstant() {
        int[] ints = ascending(N);
        long[] longs = TestSupport.toLongs(ints);
        double[] doubles = TestSupport.toDoubles(ints);
        assertTrue(allocated(() -> Sequences.nthElement(ints.clone(), N / 2)) < 4L * N + 256);
        assertTrue(allocated(() -> Sequences.nthElement(longs.clone(), N / 2)) < 8L * N + 256);
        assertTrue(allocated(() -> Sequences.nthElement(doubles.clone(), N / 2)) < 8L * N + 256);
        // The clones are the measure's; beyond them what is left is the comparator object.
        int[] running = shuffled(N, 0x5EEDAL);
        assertTrue(allocated(() -> Sequences.nthElement(running, N / 2)) < 256);
    }

    // ----------------------------------------------------------------- merge

    @Test
    void mergeComparesAtMostNPlusMMinusOne() {
        for (int n : new int[] {N, 2 * N}) {
            Tally tally = new Tally();
            int[] even = IntStream.range(0, n).map(i -> 2 * i).toArray();
            int[] odd = IntStream.range(0, n).map(i -> 2 * i + 1).toArray();
            assertEquals(2 * n, Sequences.merge(counted(tally, even), counted(tally, odd)).size());
            assertTrue(tally.comparisons <= 2L * n - 1, "fully interleaved: " + tally.comparisons);
            assertTrue(tally.comparisons >= 2L * n - 2, "fully interleaved: " + tally.comparisons);

            tally = new Tally();
            Sequences.merge(counted(tally, even), counted(tally, IntStream.range(0, n).map(i -> 2 * n + i).toArray()));
            assertEquals(n, tally.comparisons, "one list drains first and the rest is copied without a comparison");
        }
    }

    @Test
    void mergeWalksEachListByItsIteratorSoALinkedListCostsNoMore() {
        class NoGet<T> extends LinkedList<T> {
            NoGet(List<T> items) {
                super(items);
            }

            @Override
            public T get(int index) {
                throw new AssertionError("walked by index");
            }
        }
        List<Integer> out = Sequences.merge(new NoGet<>(boxed(1, 3)), new NoGet<>(boxed(2, 4)));
        assertEquals(boxed(1, 2, 3, 4), out);
    }

    @Test
    void mergeAllocatesTheResultAndNothingElse() {
        int[] even = IntStream.range(0, N).map(i -> 2 * i).toArray();
        int[] odd = IntStream.range(0, N).map(i -> 2 * i + 1).toArray();
        assertTrue(allocated(() -> Sequences.merge(even, odd)) <= 4L * 2 * N + 64);
        long[] le = TestSupport.toLongs(even);
        long[] lo = TestSupport.toLongs(odd);
        assertTrue(allocated(() -> Sequences.merge(le, lo)) <= 8L * 2 * N + 64);
        double[] de = TestSupport.toDoubles(even);
        double[] dd = TestSupport.toDoubles(odd);
        assertTrue(allocated(() -> Sequences.merge(de, dd)) <= 8L * 2 * N + 64);
    }

    // ------------------------------------------------------ smallest, largest

    private static long comparisonsOf(int n, boolean smallest, int k) {
        Tally tally = new Tally();
        List<Counted> items = counted(tally, shuffled(n, 0x5EED9L + n + k));
        if (smallest) {
            Sequences.smallest(items, k);
        } else {
            Sequences.largest(items, k);
        }
        return tally.comparisons;
    }

    @Test
    void smallestAndLargestCostLinearPlusKLogK() {
        for (int n : new int[] {N, 2 * N}) {
            for (int k : new int[] {16, n / 4, n}) {
                long bound = 8L * n + 2L * k * log2(k);
                assertTrue(comparisonsOf(n, true, k) < bound, "smallest n=" + n + " k=" + k);
                assertTrue(comparisonsOf(n, false, k) < bound, "largest n=" + n + " k=" + k);
            }
        }
    }

    @Test
    void smallestAndLargestSpaceIsTheCopy() {
        int[] v = shuffled(N, 0x5EEDBL);
        assertTrue(allocated(() -> Sequences.smallest(v, 8)) < 4L * N + 1024);
        assertTrue(allocated(() -> Sequences.largest(v, 8)) < 4L * N + 1024);
    }

    // --------------------------------------------------------------- chunk_by

    @Test
    void chunkByAsksOncePerNeighbouringPair() {
        for (int n : new int[] {N, 2 * N}) {
            long[] calls = new long[1];
            Sequences.chunkBy(boxed(ascending(n)), (Integer x, Integer y) -> {
                calls[0]++;
                return x % 16 != 15;
            });
            assertEquals(n - 1, calls[0]);
        }
    }

    // ------------------------------------------------------------ zip_longest

    @Test
    void zipLongestWalksEachSideOnceAndProducesTheLongerLength() {
        for (int n : new int[] {N, 2 * N}) {
            TestSupport.Once<Integer> a = new TestSupport.Once<>(boxed(ascending(n)));
            TestSupport.Once<Integer> b = new TestSupport.Once<>(boxed(ascending(n / 2)));
            assertEquals(n, Sequences.zipLongest(a, b, 0).size());
            assertEquals(n, a.consumed);
            assertEquals(n / 2, b.consumed);
        }
    }

    // ----------------------------------------------------------- combinatorics

    @Test
    void eachCombinationAndPermutationReadsRElements() {
        for (int r : new int[] {3, 6}) {
            CountingList<Integer> values = new CountingList<>(boxed(ascending(10)));
            List<List<Integer>> combos = Combinatorics.combinations(values, r).limit(50).toList();
            assertEquals(50, combos.size());
            assertEquals(50L * r, values.gets, "O(r) per item");

            values.gets = 0;
            List<List<Integer>> perms = Combinatorics.permutations(values, r).limit(50).toList();
            assertEquals(50, perms.size());
            assertEquals(50L * r, values.gets, "O(r) per item");
        }
    }

    @Test
    void nextPermutationIsAmortizedConstantSwapsAndBoundedEachCall() {
        double previous = 0;
        for (int n : new int[] {7, 8, 9}) {
            CountingList<Integer> values = new CountingList<>(boxed(ascending(n)));
            long calls = 0;
            long mostSets = 0;
            boolean more = true;
            while (more) {
                long before = values.sets;
                more = Combinatorics.nextPermutation(values);
                mostSets = Math.max(mostSets, values.sets - before);
                calls++;
            }
            assertTrue(mostSets <= n + 2L, "worst call: " + mostSets + " sets for n=" + n);
            double amortized = (double) values.sets / calls;
            assertTrue(amortized < 6.0, "amortized " + amortized + " sets for n=" + n);
            if (previous != 0) {
                assertTrue(amortized < previous * 1.2, "amortized cost grows with n: " + previous + " -> " + amortized);
            }
            previous = amortized;
        }
    }

    @Test
    void prevPermutationIsAmortizedConstantSwapsAndBoundedEachCall() {
        int n = 8;
        List<Integer> start = boxed(ascending(n));
        Collections.reverse(start);
        CountingList<Integer> values = new CountingList<>(start);
        long calls = 0;
        long mostSets = 0;
        boolean more = true;
        while (more) {
            long before = values.sets;
            more = Combinatorics.prevPermutation(values);
            mostSets = Math.max(mostSets, values.sets - before);
            calls++;
        }
        assertTrue(mostSets <= n + 2L, "worst call: " + mostSets);
        assertTrue((double) values.sets / calls < 6.0);
    }

    @Test
    void nextPermutationsComparisonsAreAmortizedConstant() {
        int n = 8;
        Tally tally = new Tally();
        List<Counted> items = counted(tally, ascending(n));
        long calls = 0;
        while (Combinatorics.nextPermutation(items)) {
            calls++;
        }
        assertTrue((double) tally.comparisons / calls < 8.0, tally.comparisons + " comparisons in " + calls + " calls");
    }

    @Test
    void nextPermutationAllocatesAConstantAmountIndependentOfTheLength() {
        // The doc's row says no allocation; findings notes the subList view Java makes. The size must not grow.
        for (int n : new int[] {64, 4096}) {
            List<Integer> values = new ArrayList<>(boxed(ascending(n)));
            long bytes = allocated(() -> Combinatorics.nextPermutation(values));
            assertTrue(bytes < 256, "n=" + n + ": " + bytes + " bytes");
        }
    }

    // ----------------------------------------------------------------- minmax

    @Test
    void minMaxOnePassOfOrderN() {
        for (int n : new int[] {N, 2 * N}) {
            Tally tally = new Tally();
            MinMax.of(counted(tally, shuffled(n, 0x5EEDCL)));
            assertTrue(tally.comparisons <= 2L * (n - 1), tally.comparisons + " for n=" + n);
            assertTrue(tally.comparisons >= n - 1L);
            assertEquals(new MinMax.Pair<>(0, 3), MinMax.of(once(2, 0, 3, 1)));
        }
    }

    @Test
    void minMaxArraysAllocateOnlyTheRecord() {
        int[] ints = shuffled(N, 0x5EEDDL);
        long[] longs = TestSupport.toLongs(ints);
        double[] doubles = TestSupport.toDoubles(ints);
        assertTrue(allocated(() -> MinMax.of(ints)) < 64);
        assertTrue(allocated(() -> MinMax.of(longs)) < 64);
        assertTrue(allocated(() -> MinMax.of(doubles)) < 64);
    }

    // ------------------------------------------------- lower_bound, upper_bound

    private static int steps(int n) {
        return n == 0 ? 0 : (int) log2(n) + 1;
    }

    @Test
    void boundsUseOneComparisonPerStepAndLogarithmicSteps() {
        for (int n : new int[] {1, 2, 3, 7, 8, 1023, 1024, 1025, 4096}) {
            for (int target : new int[] {-1, 0, n / 2, n - 1, n}) {
                Tally tally = new Tally();
                List<Counted> items = counted(tally, ascending(n));
                Search.lowerBound(items, new Counted(target, tally));
                assertTrue(tally.comparisons <= steps(n), "lower n=" + n + " at " + target + ": " + tally.comparisons);

                tally = new Tally();
                items = counted(tally, ascending(n));
                Search.upperBound(items, new Counted(target, tally));
                assertTrue(tally.comparisons <= steps(n), "upper n=" + n + " at " + target + ": " + tally.comparisons);

                tally = new Tally();
                Counted[] array = counted(tally, ascending(n)).toArray(new Counted[0]);
                Search.lowerBound(array, new Counted(target, tally));
                assertTrue(tally.comparisons <= steps(n), "array lower");

                tally = new Tally();
                array = counted(tally, ascending(n)).toArray(new Counted[0]);
                Search.upperBound(array, new Counted(target, tally));
                assertTrue(tally.comparisons <= steps(n), "array upper");
            }
        }
    }

    @Test
    void boundsOverAVirtualListReadOneElementPerStep() {
        for (int n : new int[] {1 << 20, 1 << 21}) {
            Virtual values = new Virtual(n);
            Search.lowerBound(values, Integer.valueOf(n - 1));
            assertTrue(values.gets <= steps(n), values.gets + " gets for n=" + n);
            values.gets = 0;
            Search.upperBound(values, Integer.valueOf(0));
            assertTrue(values.gets <= steps(n), values.gets + " gets for n=" + n);
        }
    }

    @Test
    void boundsAllocateNothing() {
        int[] ints = ascending(N);
        long[] longs = TestSupport.toLongs(ints);
        double[] doubles = TestSupport.toDoubles(ints);
        Integer[] objects = boxed(ints).toArray(new Integer[0]);
        List<Integer> list = boxed(ints);
        Integer boxedX = N / 3;
        assertEquals(0, allocated(() -> Search.lowerBound(ints, N / 3)));
        assertEquals(0, allocated(() -> Search.upperBound(ints, N / 3)));
        assertEquals(0, allocated(() -> Search.lowerBound(longs, (long) N / 3)));
        assertEquals(0, allocated(() -> Search.upperBound(longs, (long) N / 3)));
        assertEquals(0, allocated(() -> Search.lowerBound(doubles, 1.5)));
        assertEquals(0, allocated(() -> Search.upperBound(doubles, 1.5)));
        assertEquals(0, allocated(() -> Search.lowerBound(objects, boxedX)));
        assertEquals(0, allocated(() -> Search.upperBound(objects, boxedX)));
        assertEquals(0, allocated(() -> Search.lowerBound(list, boxedX)));
        assertEquals(0, allocated(() -> Search.upperBound(list, boxedX)));
    }

    // ------------------------------------------------- symmetric_difference

    private static final class Hashed {
        final int value;
        final long[] hashes;

        Hashed(int value, long[] hashes) {
            this.value = value;
            this.hashes = hashes;
        }

        @Override
        public int hashCode() {
            hashes[0]++;
            return Integer.hashCode(value);
        }

        @Override
        public boolean equals(Object o) {
            return o instanceof Hashed h && h.value == value;
        }
    }

    @Test
    void symmetricDifferenceDoesLinearLookups() {
        for (int n : new int[] {N, 2 * N}) {
            long[] hashes = new long[1];
            Set<Hashed> a = new HashSet<>();
            Set<Hashed> b = new HashSet<>();
            for (int i = 0; i < n; i++) {
                a.add(new Hashed(i, hashes));
                b.add(new Hashed(i + n / 2, hashes));
            }
            hashes[0] = 0;
            Set<Hashed> out = Sets.symmetricDifference(a, b);
            assertEquals(n, out.size());
            assertTrue(hashes[0] >= 2L * n, hashes[0] + " hashes");
            assertTrue(hashes[0] <= 3L * n, hashes[0] + " hashes: |s| + 2|other| at the most");
        }
    }

    // ---------------------------------------------------------------- strings

    @Test
    void countSubstringAllocatesNothing() {
        String text = "ab".repeat(N);
        assertEquals(0, allocated(() -> Strings.countSubstring(text, "ab")));
        assertEquals(0, allocated(() -> Strings.countSubstring(text, "zz")));
    }

    @Test
    void withCharAtAllocationsAreLinearInTheLength() {
        long previous = 0;
        for (int n : new int[] {1 << 14, 1 << 15, 1 << 16}) {
            String text = "a".repeat(n);
            long bytes = allocated(() -> Strings.withCharAt(text, n / 2, 'b'));
            assertTrue(bytes > n, "a whole copy: " + bytes + " for n=" + n);
            assertTrue(bytes < 4L * n + 256, bytes + " bytes for n=" + n);
            if (previous != 0) {
                assertTrue(bytes < previous * 2.4, previous + " -> " + bytes);
            }
            previous = bytes;
        }
    }
}
