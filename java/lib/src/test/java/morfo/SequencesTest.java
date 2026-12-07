package morfo;

import static morfo.TestSupport.boxed;
import static morfo.TestSupport.everyArray;
import static morfo.TestSupport.once;
import static morfo.TestSupport.toDoubles;
import static morfo.TestSupport.toLongs;
import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotSame;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashSet;
import java.util.LinkedHashSet;
import java.util.LinkedList;
import java.util.List;
import java.util.Objects;
import java.util.Random;
import java.util.Set;
import morfo.collections.Sequences;
import morfo.collections.Sequences.Pair;
import org.junit.jupiter.api.Test;

/** Every arm of Sequences, against docs/modules/collections.md. */
class SequencesTest {

    private static final double NAN = Double.NaN;

    /** Elements equal by key and told apart by identity. */
    private record Tagged(int key, String tag) implements Comparable<Tagged> {
        @Override
        public int compareTo(Tagged o) {
            return Integer.compare(key, o.key);
        }
    }

    private record Person(String name, int age) {
    }

    private static boolean sortedByLoop(int[] v) {
        for (int i = 1; i < v.length; i++) {
            if (v[i] < v[i - 1]) {
                return false;
            }
        }
        return true;
    }

    private static int[] sorted(int[] v) {
        int[] copy = v.clone();
        Arrays.sort(copy);
        return copy;
    }

    private static int[] reversed(int[] v) {
        int[] out = new int[v.length];
        for (int i = 0; i < v.length; i++) {
            out[i] = v[v.length - 1 - i];
        }
        return out;
    }

    private static int[] unbox(List<Integer> list) {
        return list.stream().mapToInt(Integer::intValue).toArray();
    }

    // ---------------------------------------------------------------- isSorted

    @Test
    void isSortedEveryArmOverEverySmallArray() {
        everyArray(5, 3, v -> {
            boolean want = sortedByLoop(v);
            String at = Arrays.toString(v);
            assertEquals(want, Sequences.isSorted(boxed(v)), at);
            assertEquals(want, Sequences.isSorted(boxed(v).toArray(new Integer[0])), at);
            assertEquals(want, Sequences.isSorted(v), at);
            assertEquals(want, Sequences.isSorted(toLongs(v)), at);
            assertEquals(want, Sequences.isSorted(toDoubles(v)), at);
            assertEquals(want, Sequences.isSorted(boxed(v), Comparator.<Integer>naturalOrder()), at);
            assertEquals(want, Sequences.isSorted(boxed(v).toArray(new Integer[0]), Comparator.<Integer>naturalOrder()), at);
        });
    }

    @Test
    void isSortedAtTheLimitsDoesNotSubtract() {
        assertTrue(Sequences.isSorted(new int[] {Integer.MIN_VALUE, Integer.MAX_VALUE}));
        assertFalse(Sequences.isSorted(new int[] {Integer.MAX_VALUE, Integer.MIN_VALUE}));
        assertTrue(Sequences.isSorted(new long[] {Long.MIN_VALUE, Long.MAX_VALUE}));
        assertFalse(Sequences.isSorted(new long[] {Long.MAX_VALUE, Long.MIN_VALUE}));
        assertTrue(Sequences.isSorted(List.of(Integer.MIN_VALUE, Integer.MAX_VALUE)));
        assertFalse(Sequences.isSorted(new Long[] {Long.MAX_VALUE, Long.MIN_VALUE}));
    }

    @Test
    void isSortedEmptyAndOneElementAreSorted() {
        assertTrue(Sequences.isSorted(List.<Integer>of()));
        assertTrue(Sequences.isSorted(new Integer[0]));
        assertTrue(Sequences.isSorted(new int[0]));
        assertTrue(Sequences.isSorted(new long[0]));
        assertTrue(Sequences.isSorted(new double[0]));
        assertTrue(Sequences.isSorted(List.of(7)));
        assertTrue(Sequences.isSorted(new Integer[] {7}));
        assertTrue(Sequences.isSorted(new int[] {7}));
        assertTrue(Sequences.isSorted(new long[] {7}));
        assertTrue(Sequences.isSorted(new double[] {7}));
    }

    @Test
    void isSortedPrimitiveDoubleTakesNanAsUnsorted() {
        assertFalse(Sequences.isSorted(new double[] {1.0, NAN}));
        assertFalse(Sequences.isSorted(new double[] {NAN, 1.0}));
        assertFalse(Sequences.isSorted(new double[] {NAN, NAN}));
        assertFalse(Sequences.isSorted(new double[] {1.0, NAN, 2.0}));
        assertFalse(Sequences.isSorted(new double[] {1.0, 2.0, NAN}));
        assertTrue(Sequences.isSorted(new double[] {NAN}), "one element, no neighbour");
    }

    @Test
    void isSortedBoxedDoubleUsesTheTotalOrder() {
        assertTrue(Sequences.isSorted(List.of(1.0, NAN)));
        assertFalse(Sequences.isSorted(List.of(NAN, 1.0)));
        assertTrue(Sequences.isSorted(List.of(NAN, NAN)));
        assertTrue(Sequences.isSorted(new Double[] {1.0, NAN}));
        assertFalse(Sequences.isSorted(new Double[] {NAN, 1.0}));
    }

    @Test
    void isSortedSignedZeroDiffersBetweenTheArms() {
        assertTrue(Sequences.isSorted(new double[] {0.0, -0.0}), "the primitive <= calls them equal");
        assertFalse(Sequences.isSorted(List.of(0.0, -0.0)), "compareTo puts -0.0 first");
        assertTrue(Sequences.isSorted(List.of(-0.0, 0.0)));
    }

    @Test
    void isSortedByComparator() {
        assertTrue(Sequences.isSorted(List.of(3, 2, 2, 1), Comparator.reverseOrder()));
        assertFalse(Sequences.isSorted(List.of(1, 2), Comparator.reverseOrder()));
        assertTrue(Sequences.isSorted(new Integer[] {3, 2}, Comparator.reverseOrder()));
        assertFalse(Sequences.isSorted(new Integer[] {2, 3}, Comparator.reverseOrder()));
    }

    @Test
    void isSortedComparatorTakesAnElementTypeThatIsNotComparable() {
        Person a = new Person("a", 30);
        Person b = new Person("b", 40);
        assertTrue(Sequences.isSorted(List.of(a, b), Comparator.comparingInt(Person::age)));
        assertFalse(Sequences.isSorted(new Person[] {b, a}, Comparator.comparingInt(Person::age)));
    }

    @Test
    void isSortedComparatorNotCalledOnEmptyOrOne() {
        Comparator<Integer> never = (x, y) -> {
            throw new AssertionError("called");
        };
        assertTrue(Sequences.isSorted(List.<Integer>of(), never));
        assertTrue(Sequences.isSorted(List.of(1), never));
        assertTrue(Sequences.isSorted(new Integer[0], never));
        assertTrue(Sequences.isSorted(new Integer[] {1}, never));
    }

    @Test
    void isSortedWalksAOnceOnlySourceOnce() {
        assertTrue(Sequences.isSorted(once(1, 2, 3)));
        assertTrue(Sequences.isSorted(once(3, 2), Comparator.<Integer>reverseOrder()));
    }

    // ---------------------------------------------------------------- uniqueBy

    @Test
    void uniqueByKeepsTheFirstOfEachAdjacentRun() {
        Tagged a1 = new Tagged(1, "a1");
        Tagged a2 = new Tagged(1, "a2");
        Tagged b = new Tagged(2, "b");
        Tagged a3 = new Tagged(1, "a3");
        List<Tagged> out = Sequences.uniqueBy(List.of(a1, a2, b, a3), Tagged::key);
        assertEquals(3, out.size());
        assertSame(a1, out.get(0));
        assertSame(b, out.get(1));
        assertSame(a3, out.get(2), "adjacent, not distinct: a later run of the same key survives");
    }

    @Test
    void uniqueByEmptyAndSingle() {
        assertEquals(List.of(), Sequences.uniqueBy(List.<Integer>of(), x -> x));
        assertEquals(List.of(4), Sequences.uniqueBy(List.of(4), x -> x));
    }

    @Test
    void uniqueByFoldsNullKeysAndUsesHostEquality() {
        assertEquals(List.of(1, 3), Sequences.uniqueBy(List.of(1, 2, 3), x -> x == 3 ? "x" : null));
        assertEquals(Arrays.asList(null, 1), Sequences.uniqueBy(Arrays.asList(null, null, 1), x -> x));
        // Double's own equals: a NaN key folds, and 0.0 and -0.0 are two keys.
        assertEquals(List.of(NAN), Sequences.uniqueBy(List.of(NAN, NAN), x -> x));
        assertEquals(List.of(0.0, -0.0), Sequences.uniqueBy(List.of(0.0, -0.0), x -> x));
        assertEquals(List.of("a"), Sequences.uniqueBy(List.of("a", new String("a")), x -> x));
    }

    @Test
    void uniqueByReturnsANewListAndLeavesTheInput() {
        List<Integer> input = new ArrayList<>(List.of(1, 1, 2));
        List<Integer> out = Sequences.uniqueBy(input, x -> x);
        assertEquals(List.of(1, 1, 2), input);
        assertNotSame(input, out);
        out.add(9);
        assertEquals(3, input.size());
        assertEquals(List.of(1, 2), Sequences.uniqueBy(List.of(1, 1, 2), x -> x), "an immutable list is fine");
    }

    @Test
    void uniqueByWalksAOnceOnlySource() {
        assertEquals(List.of(1, 2), Sequences.uniqueBy(once(1, 1, 2), x -> x));
    }

    // ---------------------------------------------------------------- sample

    @Test
    void sampleHoldsKDistinctPositions() {
        List<Integer> values = boxed(0, 1, 2, 3, 4, 5, 6, 7, 8, 9);
        for (int k = 0; k <= 10; k++) {
            List<Integer> out = Sequences.sample(values, k);
            assertEquals(k, out.size());
            assertEquals(k, new HashSet<>(out).size(), "without replacement");
            assertTrue(values.containsAll(out));
        }
    }

    @Test
    void sampleByPositionKeepsDuplicates() {
        assertEquals(List.of(7, 7, 7), Sequences.sample(List.of(7, 7, 7), 3));
    }

    @Test
    void sampleOutOfRangeIsAnError() {
        List<Integer> values = List.of(1, 2);
        assertThrows(IllegalArgumentException.class, () -> Sequences.sample(values, -1));
        assertThrows(IllegalArgumentException.class, () -> Sequences.sample(values, 3));
        assertThrows(IllegalArgumentException.class, () -> Sequences.sample(values, Integer.MIN_VALUE));
        assertThrows(IllegalArgumentException.class, () -> Sequences.sample(values, Integer.MAX_VALUE));
        assertEquals(List.of(), Sequences.sample(values, 0));
        assertEquals(List.of(), Sequences.sample(List.of(), 0));
        assertThrows(IllegalArgumentException.class, () -> Sequences.sample(List.of(), 1));
    }

    @Test
    void sampleNeverTouchesTheInput() {
        List<Integer> values = new ArrayList<>(List.of(5, 4, 3, 2, 1));
        Sequences.sample(values, 3);
        assertEquals(List.of(5, 4, 3, 2, 1), values);
        assertEquals(2, Sequences.sample(List.of(1, 2, 3), 2).size(), "an immutable list is fine");
    }

    /** Chi-squared over the 20 ordered draws of 2 from 5; the threshold is p < 1e-9, so it does not fail by chance. */
    @Test
    void sampleIsUniform() {
        int n = 5;
        int draws = 200_000;
        int[][] seen = new int[n][n];
        List<Integer> values = boxed(0, 1, 2, 3, 4);
        for (int i = 0; i < draws; i++) {
            List<Integer> out = Sequences.sample(values, 2);
            seen[out.get(0)][out.get(1)]++;
        }
        double expected = draws / 20.0;
        double chi2 = 0;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                if (i == j) {
                    assertEquals(0, seen[i][j]);
                } else {
                    chi2 += Math.pow(seen[i][j] - expected, 2) / expected;
                }
            }
        }
        assertTrue(chi2 < 85.0, "chi2 with 19 degrees of freedom: " + chi2);
    }

    // ------------------------------------------------------------- nthElement

    private static void assertSelected(int[] original, int[] after, int k, long answer) {
        int[] want = sorted(original);
        String at = Arrays.toString(original) + " k=" + k;
        assertEquals(want[k], answer, at);
        assertEquals(want[k], after[k], at);
        for (int i = 0; i < k; i++) {
            assertTrue(after[i] <= after[k], at);
        }
        for (int i = k + 1; i < after.length; i++) {
            assertTrue(after[i] >= after[k], at);
        }
        assertArrayEquals(want, sorted(after), "a rearrangement: " + at);
    }

    private static void selectEveryArm(int[] v, int k) {
        int[] ints = v.clone();
        assertSelected(v, ints, k, Sequences.nthElement(ints, k));

        long[] longs = toLongs(v);
        long answer = Sequences.nthElement(longs, k);
        assertSelected(v, Arrays.stream(longs).mapToInt(x -> (int) x).toArray(), k, answer);

        double[] doubles = toDoubles(v);
        double d = Sequences.nthElement(doubles, k);
        assertSelected(v, Arrays.stream(doubles).mapToInt(x -> (int) x).toArray(), k, (long) d);

        List<Integer> array = boxed(v);
        int a = Sequences.nthElement(array, k);
        assertSelected(v, unbox(array), k, a);

        List<Integer> linked = new LinkedList<>(boxed(v));
        int l = Sequences.nthElement(linked, k);
        assertSelected(v, unbox(linked), k, l);
    }

    @Test
    void nthElementEveryArmOverEverySmallArray() {
        everyArray(6, 3, v -> {
            for (int k = 0; k < v.length; k++) {
                selectEveryArm(v, k);
            }
        });
    }

    @Test
    void nthElementPatternsAroundTheInsertionCutoff() {
        for (int n : new int[] {15, 16, 17, 18, 33, 64, 257}) {
            int[] ascending = new int[n];
            int[] pipe = new int[n];
            int[] equal = new int[n];
            for (int i = 0; i < n; i++) {
                ascending[i] = i;
                pipe[i] = Math.min(i, n - 1 - i);
                equal[i] = 5;
            }
            for (int[] shape : new int[][] {ascending, reversed(ascending), pipe, equal}) {
                for (int k : new int[] {0, 1, n / 2, n - 2, n - 1}) {
                    selectEveryArm(shape, k);
                }
            }
        }
    }

    @Test
    void nthElementSeededRandom() {
        long seed = 0x5EED1L;
        Random random = new Random(seed);
        for (int round = 0; round < 400; round++) {
            int n = 1 + random.nextInt(600);
            int bound = 1 + random.nextInt(n * 2);
            int[] v = random.ints(n, 0, bound).toArray();
            int k = random.nextInt(n);
            int[] ints = v.clone();
            int got = Sequences.nthElement(ints, k);
            assertEquals(sorted(v)[k], got, "seed " + seed + " round " + round);
            assertSelected(v, ints, k, got);
        }
    }

    @Test
    void nthElementAtTheLimitsOfTheType() {
        int[] v = {Integer.MAX_VALUE, Integer.MIN_VALUE, 0, -1, 1};
        assertEquals(-1, Sequences.nthElement(v.clone(), 1));
        assertEquals(Integer.MIN_VALUE, Sequences.nthElement(v.clone(), 0));
        assertEquals(Integer.MAX_VALUE, Sequences.nthElement(v.clone(), 4));
        long[] w = {Long.MAX_VALUE, Long.MIN_VALUE, 0L};
        assertEquals(0L, Sequences.nthElement(w.clone(), 1));
        assertEquals(Long.MIN_VALUE, Sequences.nthElement(w.clone(), 0));
    }

    @Test
    void nthElementDoubleUsesTheTotalOrderOfArraysSort() {
        double[] source = {NAN, 1.0, -0.0, 0.0, Double.NEGATIVE_INFINITY, Double.POSITIVE_INFINITY, NAN};
        double[] reference = source.clone();
        Arrays.sort(reference);
        for (int k = 0; k < source.length; k++) {
            double[] copy = source.clone();
            double got = Sequences.nthElement(copy, k);
            assertEquals(0, Double.compare(reference[k], got), "k=" + k);
            assertEquals(0, Double.compare(reference[k], copy[k]), "k=" + k);
        }
    }

    @Test
    void nthElementObjectArmOrdersByCompareTo() {
        List<String> words = new ArrayList<>(List.of("pear", "apple", "fig"));
        assertEquals("fig", Sequences.nthElement(words, 1));
        assertEquals("fig", words.get(1));
    }

    @Test
    void nthElementKOutOfRangeRaisesAndLeavesTheInput() {
        int[] ints = {3, 1, 2};
        for (int k : new int[] {-1, 3, Integer.MAX_VALUE, Integer.MIN_VALUE}) {
            assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(ints, k));
            assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new long[] {3, 1, 2}, k));
            assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new double[] {3, 1, 2}, k));
            assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new ArrayList<>(List.of(3, 1, 2)), k));
            assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new LinkedList<>(List.of(3, 1, 2)), k));
        }
        assertArrayEquals(new int[] {3, 1, 2}, ints);
        assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new int[0], 0));
        assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new long[0], 0));
        assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new double[0], 0));
        assertThrows(IndexOutOfBoundsException.class, () -> Sequences.nthElement(new ArrayList<Integer>(), 0));
    }

    @Test
    void nthElementSurvivesLengthsARecursiveQuickselectWouldNot() {
        int n = 1 << 21;
        int[] equal = new int[n];
        assertEquals(0, Sequences.nthElement(equal, n / 2));
        int[] ascending = new int[n];
        Arrays.setAll(ascending, i -> i);
        assertEquals(n / 2, Sequences.nthElement(ascending, n / 2));
        int[] descending = new int[n];
        Arrays.setAll(descending, i -> n - i);
        assertEquals(n - n / 3, Sequences.nthElement(descending, n - 1 - n / 3));
    }

    // ------------------------------------------------------------------ merge

    private static boolean nondecreasing(int[] v) {
        return sortedByLoop(v);
    }

    @Test
    void mergeEveryArmOverEverySmallSortedPair() {
        everyArray(4, 3, a -> {
            if (!nondecreasing(a)) {
                return;
            }
            everyArray(3, 3, b -> {
                if (!nondecreasing(b)) {
                    return;
                }
                int[] all = Arrays.copyOf(a, a.length + b.length);
                System.arraycopy(b, 0, all, a.length, b.length);
                Arrays.sort(all);
                String at = Arrays.toString(a) + Arrays.toString(b);
                assertArrayEquals(all, Sequences.merge(a, b), at);
                assertArrayEquals(toLongs(all), Sequences.merge(toLongs(a), toLongs(b)), at);
                assertArrayEquals(toDoubles(all), Sequences.merge(toDoubles(a), toDoubles(b)), at);
                assertEquals(boxed(all), Sequences.merge(boxed(a), boxed(b)), at);
                assertEquals(boxed(all), Sequences.merge(new LinkedList<>(boxed(a)), new LinkedList<>(boxed(b))), at);
            });
        });
    }

    @Test
    void mergeTiesTakeTheFirstListsElementFirst() {
        Tagged a1 = new Tagged(1, "a1");
        Tagged b1 = new Tagged(1, "b1");
        Tagged b2 = new Tagged(1, "b2");
        Tagged a2 = new Tagged(1, "a2");
        List<Tagged> out = Sequences.merge(List.of(a1, a2), List.of(b1, b2));
        assertSame(a1, out.get(0));
        assertSame(a2, out.get(1));
        assertSame(b1, out.get(2));
        assertSame(b2, out.get(3));
    }

    @Test
    void mergeUnsortedInputCompletesWithEveryElement() {
        everyArray(4, 3, a -> {
            everyArray(3, 3, b -> {
                int[] out = Sequences.merge(a, b);
                int[] all = Arrays.copyOf(a, a.length + b.length);
                System.arraycopy(b, 0, all, a.length, b.length);
                assertArrayEquals(sorted(all), sorted(out), Arrays.toString(a) + Arrays.toString(b));
                assertEquals(boxed(sorted(all)), Sequences.merge(boxed(a), boxed(b)).stream().sorted().toList());
            });
        });
    }

    @Test
    void mergeLeavesTheInputsAndNeverReturnsOne() {
        int[] a = {1, 3};
        int[] b = {2};
        Sequences.merge(a, b);
        assertArrayEquals(new int[] {1, 3}, a);
        assertArrayEquals(new int[] {2}, b);
        int[] alone = {1};
        assertNotSame(alone, Sequences.merge(alone, new int[0]));
        assertNotSame(alone, Sequences.merge(new int[0], alone));
        long[] la = {1};
        assertNotSame(la, Sequences.merge(la, new long[0]));
        double[] da = {1};
        assertNotSame(da, Sequences.merge(da, new double[0]));
        List<Integer> l = List.of(1);
        List<Integer> out = Sequences.merge(l, List.<Integer>of());
        assertNotSame(l, out);
        out.add(2);
        assertEquals(List.of(1, 2), out);
    }

    @Test
    void mergeDoubleOrdersAsArraysSortDoes() {
        double[] a = {-0.0, 1.0, NAN};
        double[] b = {0.0, Double.POSITIVE_INFINITY, NAN};
        double[] want = {-0.0, 0.0, 1.0, Double.POSITIVE_INFINITY, NAN, NAN};
        double[] got = Sequences.merge(a, b);
        assertEquals(want.length, got.length);
        for (int i = 0; i < want.length; i++) {
            assertEquals(0, Double.compare(want[i], got[i]), "at " + i);
        }
    }

    @Test
    void mergeAtTheLimitsOfTheType() {
        assertArrayEquals(new int[] {Integer.MIN_VALUE, 0, Integer.MAX_VALUE},
                Sequences.merge(new int[] {Integer.MIN_VALUE, Integer.MAX_VALUE}, new int[] {0}));
        assertArrayEquals(new long[] {Long.MIN_VALUE, 0L, Long.MAX_VALUE},
                Sequences.merge(new long[] {0L}, new long[] {Long.MIN_VALUE, Long.MAX_VALUE}));
    }

    // ------------------------------------------------------ smallest, largest

    @Test
    void smallestAndLargestEveryArmOverEverySmallArray() {
        everyArray(5, 3, v -> {
            int[] asc = sorted(v);
            int[] desc = reversed(asc);
            for (int k = 0; k <= v.length + 1; k++) {
                int keep = Math.min(k, v.length);
                int[] low = Arrays.copyOf(asc, keep);
                int[] high = Arrays.copyOf(desc, keep);
                String at = Arrays.toString(v) + " k=" + k;
                assertArrayEquals(low, Sequences.smallest(v, k), at);
                assertArrayEquals(high, Sequences.largest(v, k), at);
                assertArrayEquals(toLongs(low), Sequences.smallest(toLongs(v), k), at);
                assertArrayEquals(toLongs(high), Sequences.largest(toLongs(v), k), at);
                assertArrayEquals(toDoubles(low), Sequences.smallest(toDoubles(v), k), at);
                assertArrayEquals(toDoubles(high), Sequences.largest(toDoubles(v), k), at);
                assertEquals(boxed(low), Sequences.smallest(boxed(v), k), at);
                assertEquals(boxed(high), Sequences.largest(boxed(v), k), at);
            }
        });
    }

    @Test
    void smallestAndLargestRejectANegativeK() {
        for (int k : new int[] {-1, Integer.MIN_VALUE}) {
            assertThrows(IllegalArgumentException.class, () -> Sequences.smallest(List.of(1), k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.largest(List.of(1), k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.smallest(new int[] {1}, k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.largest(new int[] {1}, k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.smallest(new long[] {1}, k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.largest(new long[] {1}, k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.smallest(new double[] {1}, k));
            assertThrows(IllegalArgumentException.class, () -> Sequences.largest(new double[] {1}, k));
        }
    }

    @Test
    void smallestAndLargestTakeAnEnormousK() {
        int big = Integer.MAX_VALUE;
        assertArrayEquals(new int[] {1, 2}, Sequences.smallest(new int[] {2, 1}, big));
        assertArrayEquals(new int[] {2, 1}, Sequences.largest(new int[] {1, 2}, big));
        assertArrayEquals(new long[] {1, 2}, Sequences.smallest(new long[] {2, 1}, big));
        assertArrayEquals(new long[] {2, 1}, Sequences.largest(new long[] {1, 2}, big));
        assertArrayEquals(new double[] {1, 2}, Sequences.smallest(new double[] {2, 1}, big));
        assertArrayEquals(new double[] {2, 1}, Sequences.largest(new double[] {1, 2}, big));
        assertEquals(List.of(1, 2), Sequences.smallest(List.of(2, 1), big));
        assertEquals(List.of(2, 1), Sequences.largest(List.of(1, 2), big));
    }

    @Test
    void smallestAndLargestLeaveTheInputAndReturnANewOne() {
        int[] ints = {3, 1, 2};
        assertNotSame(ints, Sequences.smallest(ints, 3));
        assertNotSame(ints, Sequences.largest(ints, 9));
        Sequences.smallest(ints, 2);
        Sequences.largest(ints, 2);
        assertArrayEquals(new int[] {3, 1, 2}, ints);

        long[] longs = {3, 1, 2};
        assertNotSame(longs, Sequences.smallest(longs, 3));
        Sequences.largest(longs, 1);
        assertArrayEquals(new long[] {3, 1, 2}, longs);

        double[] doubles = {3, 1, 2};
        assertNotSame(doubles, Sequences.largest(doubles, 3));
        Sequences.smallest(doubles, 1);
        assertArrayEquals(new double[] {3, 1, 2}, doubles);

        List<Integer> list = new ArrayList<>(List.of(3, 1, 2));
        List<Integer> low = Sequences.smallest(list, 3);
        low.set(0, 99);
        List<Integer> high = Sequences.largest(list, 1);
        high.set(0, 99);
        assertEquals(List.of(3, 1, 2), list);
        assertEquals(List.of(1), Sequences.smallest(List.of(3, 1), 1), "an immutable list is fine");
        assertEquals(List.of(3), Sequences.largest(List.of(3, 1), 1));
    }

    @Test
    void smallestAndLargestOverDoublesOrderAsDoubleCompare() {
        double[] v = {NAN, 0.0, -0.0, 1.0};
        double[] low = Sequences.smallest(v, 2);
        assertEquals(0, Double.compare(-0.0, low[0]));
        assertEquals(0, Double.compare(0.0, low[1]));
        double[] high = Sequences.largest(v, 2);
        assertTrue(Double.isNaN(high[0]), "NaN is the largest value there is");
        assertEquals(1.0, high[1]);
    }

    @Test
    void smallestAndLargestSeededAgainstASort() {
        long seed = 0x5EED2L;
        Random random = new Random(seed);
        for (int round = 0; round < 300; round++) {
            int n = 1 + random.nextInt(400);
            int[] v = random.ints(n, -50, 50).toArray();
            int k = random.nextInt(n + 2);
            int keep = Math.min(k, n);
            assertArrayEquals(Arrays.copyOf(sorted(v), keep), Sequences.smallest(v, k), "seed " + seed + " round " + round);
            assertArrayEquals(Arrays.copyOf(reversed(sorted(v)), keep), Sequences.largest(v, k), "seed " + seed + " round " + round);
        }
    }

    // ---------------------------------------------------------------- chunkBy

    @Test
    void chunkByCutsRunsInOrder() {
        assertEquals(List.of(List.of(1, 1), List.of(2), List.of(3, 3)),
                Sequences.chunkBy(List.of(1, 1, 2, 3, 3), Objects::equals));
        assertEquals(List.of(List.of(2, 4), List.of(1, 3), List.of(6)),
                Sequences.chunkBy(List.of(2, 4, 1, 3, 6), (a, b) -> a % 2 == b % 2));
    }

    @Test
    void chunkByKeepsTheLastRunAndHandlesEmptyAndOne() {
        assertEquals(List.of(), Sequences.chunkBy(List.<Integer>of(), Objects::equals));
        assertEquals(List.of(List.of(9)), Sequences.chunkBy(List.of(9), (a, b) -> {
            throw new AssertionError("no pair to ask about");
        }));
    }

    @Test
    void chunkByAsksAboutPreviousThenCurrent() {
        List<String> asked = new ArrayList<>();
        Sequences.chunkBy(List.of(1, 2, 3), (a, b) -> {
            asked.add(a + "," + b);
            return true;
        });
        assertEquals(List.of("1,2", "2,3"), asked);
    }

    @Test
    void chunkByHandlesNullElements() {
        assertEquals(List.of(Arrays.asList(null, null), List.of(1)),
                Sequences.chunkBy(Arrays.asList(null, null, 1), Objects::equals));
    }

    @Test
    void chunkByMakesEachRunNewAndLeavesTheInput() {
        List<Integer> input = new ArrayList<>(List.of(1, 1, 2));
        List<List<Integer>> runs = Sequences.chunkBy(input, Objects::equals);
        runs.get(0).clear();
        assertEquals(List.of(1, 1, 2), input);
        assertEquals(List.of(2), runs.get(1));
    }

    @Test
    void chunkByWalksAOnceOnlySource() {
        assertEquals(List.of(List.of(1), List.of(2)), Sequences.chunkBy(once(1, 2), Objects::equals));
    }

    // ------------------------------------------------------------- zipLongest

    @Test
    void zipLongestPairsUntilTheLongerEnds() {
        assertEquals(List.of(new Pair<>(1, 9), new Pair<>(2, 0), new Pair<>(3, 0)),
                Sequences.zipLongest(List.of(1, 2, 3), List.of(9), 0));
        assertEquals(List.of(new Pair<>(1, 9), new Pair<>(0, 8)),
                Sequences.zipLongest(List.of(1), List.of(9, 8), 0));
        assertEquals(List.of(new Pair<>(1, 9)), Sequences.zipLongest(List.of(1), List.of(9), 0));
    }

    @Test
    void zipLongestEmptyInputs() {
        assertEquals(List.of(), Sequences.zipLongest(List.<Integer>of(), List.<Integer>of(), 0));
        assertEquals(List.of(new Pair<>(0, 1)), Sequences.zipLongest(List.of(), List.of(1), 0));
        assertEquals(List.of(new Pair<>(1, 0)), Sequences.zipLongest(List.of(1), List.of(), 0));
    }

    @Test
    void zipLongestMayHoldNull() {
        List<Pair<String>> out = Sequences.zipLongest(Arrays.asList("a", null), List.of("b"), null);
        assertEquals("a", out.get(0).first());
        assertEquals("b", out.get(0).second());
        assertEquals(null, out.get(1).first());
        assertEquals(null, out.get(1).second());
    }

    @Test
    void zipLongestTakesAnyIterableOfOneElementType() {
        Set<Integer> set = new LinkedHashSet<>(List.of(1, 2));
        List<Pair<Number>> out = Sequences.zipLongest(set, List.of(1.5), -1L);
        assertEquals(new Pair<Number>(1, 1.5), out.get(0));
        assertEquals(new Pair<Number>(2, -1L), out.get(1));
        assertEquals(List.of(new Pair<>(1, 2)), Sequences.zipLongest(once(1), once(2), 0));
    }

    @Test
    void pairIsARecord() {
        Pair<Integer> p = new Pair<>(1, 2);
        assertEquals(1, p.first());
        assertEquals(2, p.second());
        assertEquals(new Pair<>(1, 2), p);
        assertEquals(new Pair<>(1, 2).hashCode(), p.hashCode());
        assertFalse(p.equals(new Pair<>(2, 1)));
        assertTrue(p.toString().contains("first=1"));
        Object any = p;
        assertTrue(any instanceof Pair<?>(Integer a, Integer b) && a == 1 && b == 2);
    }

    @Test
    void zipLongestLeavesTheInputs() {
        List<Integer> a = new ArrayList<>(List.of(1));
        List<Integer> b = new ArrayList<>(List.of(2, 3));
        Sequences.zipLongest(a, b, 0);
        assertEquals(List.of(1), a);
        assertEquals(List.of(2, 3), b);
    }
}
