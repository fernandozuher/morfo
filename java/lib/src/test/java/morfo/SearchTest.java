package morfo;

import static morfo.TestSupport.boxed;
import static morfo.TestSupport.everyArray;
import static morfo.TestSupport.toDoubles;
import static morfo.TestSupport.toLongs;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.Arrays;
import java.util.LinkedList;
import java.util.List;
import morfo.search.Search;
import org.junit.jupiter.api.Test;

/** Every arm of Search.lowerBound and upperBound: docs/modules/search.md. */
class SearchTest {

    private static int lowerByScan(int[] v, int x) {
        int i = 0;
        while (i < v.length && v[i] < x) {
            i++;
        }
        return i;
    }

    private static int upperByScan(int[] v, int x) {
        int i = 0;
        while (i < v.length && v[i] <= x) {
            i++;
        }
        return i;
    }

    private static boolean isAscending(int[] v) {
        for (int i = 1; i < v.length; i++) {
            if (v[i] < v[i - 1]) {
                return false;
            }
        }
        return true;
    }

    @Test
    void everyArmOverEverySmallSortedArray() {
        everyArray(6, 3, v -> {
            if (!isAscending(v)) {
                return;
            }
            Integer[] objects = boxed(v).toArray(new Integer[0]);
            for (int x = -1; x <= 3; x++) {
                int lo = lowerByScan(v, x);
                int up = upperByScan(v, x);
                String at = Arrays.toString(v) + " x=" + x;
                assertEquals(lo, Search.lowerBound(v, x), at);
                assertEquals(up, Search.upperBound(v, x), at);
                assertEquals(lo, Search.lowerBound(toLongs(v), (long) x), at);
                assertEquals(up, Search.upperBound(toLongs(v), (long) x), at);
                assertEquals(lo, Search.lowerBound(toDoubles(v), (double) x), at);
                assertEquals(up, Search.upperBound(toDoubles(v), (double) x), at);
                assertEquals(lo, Search.lowerBound(boxed(v), (Integer) x), at);
                assertEquals(up, Search.upperBound(boxed(v), (Integer) x), at);
                assertEquals(lo, Search.lowerBound(objects, (Integer) x), at);
                assertEquals(up, Search.upperBound(objects, (Integer) x), at);
                assertEquals(lo, Search.lowerBound(new LinkedList<>(boxed(v)), (Integer) x), at);
                assertEquals(up, Search.upperBound(new LinkedList<>(boxed(v)), (Integer) x), at);
            }
        });
    }

    @Test
    void aRunOfEqualsIsTheHalfOpenRange() {
        int[] v = {1, 2, 2, 2, 5};
        assertEquals(1, Search.lowerBound(v, 2));
        assertEquals(4, Search.upperBound(v, 2));
    }

    @Test
    void emptyIsZeroAndAboveEveryElementIsTheLength() {
        assertEquals(0, Search.lowerBound(new int[0], 1));
        assertEquals(0, Search.upperBound(new int[0], 1));
        assertEquals(0, Search.lowerBound(new long[0], 1));
        assertEquals(0, Search.upperBound(new long[0], 1));
        assertEquals(0, Search.lowerBound(new double[0], 1));
        assertEquals(0, Search.upperBound(new double[0], 1));
        assertEquals(0, Search.lowerBound(new Integer[0], (Integer) 1));
        assertEquals(0, Search.upperBound(new Integer[0], (Integer) 1));
        assertEquals(0, Search.lowerBound(List.<Integer>of(), (Integer) 1));
        assertEquals(0, Search.upperBound(List.<Integer>of(), (Integer) 1));
        int[] v = {1, 2};
        assertEquals(2, Search.lowerBound(v, 9));
        assertEquals(2, Search.upperBound(v, 9));
        assertEquals(2, Search.lowerBound(new long[] {1, 2}, 9L));
        assertEquals(2, Search.upperBound(new double[] {1, 2}, 9.0));
        assertEquals(2, Search.lowerBound(new Integer[] {1, 2}, (Integer) 9));
        assertEquals(2, Search.upperBound(List.of(1, 2), (Integer) 9));
    }

    @Test
    void theLimitsOfEachType() {
        int[] ints = {Integer.MIN_VALUE, 0, Integer.MAX_VALUE};
        assertEquals(0, Search.lowerBound(ints, Integer.MIN_VALUE));
        assertEquals(1, Search.upperBound(ints, Integer.MIN_VALUE));
        assertEquals(2, Search.lowerBound(ints, Integer.MAX_VALUE));
        assertEquals(3, Search.upperBound(ints, Integer.MAX_VALUE));
        long[] longs = {Long.MIN_VALUE, 0L, Long.MAX_VALUE};
        assertEquals(0, Search.lowerBound(longs, Long.MIN_VALUE));
        assertEquals(3, Search.upperBound(longs, Long.MAX_VALUE));
        assertEquals(2, Search.lowerBound(new Integer[] {Integer.MIN_VALUE, 0, Integer.MAX_VALUE}, (Integer) Integer.MAX_VALUE));
        assertEquals(1, Search.upperBound(List.of(Long.MIN_VALUE, Long.MAX_VALUE), (Long) Long.MIN_VALUE));
        double[] doubles = {Double.NEGATIVE_INFINITY, -Double.MAX_VALUE, Double.MAX_VALUE, Double.POSITIVE_INFINITY};
        assertEquals(1, Search.lowerBound(doubles, -Double.MAX_VALUE));
        assertEquals(4, Search.upperBound(doubles, Double.POSITIVE_INFINITY));
    }

    @Test
    void doublesCompareWithThePrimitiveOperators() {
        double[] zeros = {-0.0, 0.0};
        assertEquals(0, Search.lowerBound(zeros, 0.0), "-0.0 is not less than 0.0");
        assertEquals(2, Search.upperBound(zeros, -0.0), "0.0 is not greater than -0.0");
    }

    @Test
    void objectsCompareByTheirOwnOrder() {
        String[] words = {"apple", "fig", "pear"};
        assertEquals(1, Search.lowerBound(words, "fig"));
        assertEquals(2, Search.upperBound(words, "fig"));
        assertEquals(1, Search.lowerBound(List.of("a", "c"), "b"));
        assertEquals(1, Search.upperBound(List.of("a", "c"), "b"));
    }

    @Test
    void anUnsortedSequenceGivesAnIndexInRangeNeverACrash() {
        everyArray(5, 3, v -> {
            Integer[] objects = boxed(v).toArray(new Integer[0]);
            for (int x = -1; x <= 3; x++) {
                int[] answers = {
                    Search.lowerBound(v, x), Search.upperBound(v, x),
                    Search.lowerBound(toLongs(v), (long) x), Search.upperBound(toLongs(v), (long) x),
                    Search.lowerBound(toDoubles(v), (double) x), Search.upperBound(toDoubles(v), (double) x),
                    Search.lowerBound(boxed(v), (Integer) x), Search.upperBound(boxed(v), (Integer) x),
                    Search.lowerBound(objects, (Integer) x), Search.upperBound(objects, (Integer) x),
                };
                for (int a : answers) {
                    assertTrue(a >= 0 && a <= v.length, Arrays.toString(v) + " gave " + a);
                }
            }
        });
    }

    @Test
    void aNanInTheSequenceGivesAnIndexInRange() {
        double[] v = {1.0, Double.NaN, 3.0};
        int lower = Search.lowerBound(v, 2.0);
        int upper = Search.upperBound(v, 2.0);
        assertTrue(lower >= 0 && lower <= 3);
        assertTrue(upper >= 0 && upper <= 3);
    }

    @Test
    void theMidpointDoesNotOverflowOnTheLongestList() {
        // lo + hi passes Integer.MAX_VALUE on the first step taken to the right.
        TestSupport.Virtual all = new TestSupport.Virtual(Integer.MAX_VALUE);
        assertEquals(Integer.MAX_VALUE - 1, Search.lowerBound(all, Integer.valueOf(Integer.MAX_VALUE - 1)));
        assertEquals(Integer.MAX_VALUE, Search.upperBound(all, Integer.valueOf(Integer.MAX_VALUE - 1)));
        assertEquals(1, Search.lowerBound(all, Integer.valueOf(1)));
        assertEquals(2, Search.upperBound(all, Integer.valueOf(1)));
    }

    @Test
    void inputIsLeftAlone() {
        int[] v = {1, 2, 3};
        Search.lowerBound(v, 2);
        Search.upperBound(v, 2);
        assertEquals(List.of(1, 2, 3), boxed(v));
    }
}
