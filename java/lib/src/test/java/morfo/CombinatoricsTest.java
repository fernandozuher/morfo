package morfo;

import static morfo.TestSupport.CountingList;
import static morfo.TestSupport.Virtual;
import static morfo.TestSupport.boxed;
import static morfo.TestSupport.everyArray;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;
import java.util.stream.IntStream;
import java.util.stream.Stream;
import morfo.combinatorics.Combinatorics;
import org.junit.jupiter.api.Test;

/** Combinatorics: docs/modules/combinatorics.md. */
class CombinatoricsTest {

    // Reference: the selections by recursion, written apart from the library's stepping.
    private static void combosInto(List<Integer> values, int r, int from, List<Integer> prefix, List<List<Integer>> out) {
        if (prefix.size() == r) {
            out.add(new ArrayList<>(prefix));
            return;
        }
        for (int i = from; i < values.size(); i++) {
            prefix.add(values.get(i));
            combosInto(values, r, i + 1, prefix, out);
            prefix.removeLast();
        }
    }

    private static void permsInto(List<Integer> values, int r, boolean[] used, List<Integer> prefix, List<List<Integer>> out) {
        if (prefix.size() == r) {
            out.add(new ArrayList<>(prefix));
            return;
        }
        for (int i = 0; i < values.size(); i++) {
            if (!used[i]) {
                used[i] = true;
                prefix.add(values.get(i));
                permsInto(values, r, used, prefix, out);
                prefix.removeLast();
                used[i] = false;
            }
        }
    }

    private static List<List<Integer>> combosOf(List<Integer> values, int r) {
        List<List<Integer>> out = new ArrayList<>();
        if (r <= values.size()) {
            combosInto(values, r, 0, new ArrayList<>(), out);
        }
        return out;
    }

    private static List<List<Integer>> permsOf(List<Integer> values, int r) {
        List<List<Integer>> out = new ArrayList<>();
        if (r <= values.size()) {
            permsInto(values, r, new boolean[values.size()], new ArrayList<>(), out);
        }
        return out;
    }

    @Test
    void combinationsMatchTheReferenceOverEverySmallArray() {
        everyArray(5, 3, v -> {
            for (int r = 0; r <= v.length + 2; r++) {
                List<Integer> values = boxed(v);
                assertEquals(combosOf(values, r), Combinatorics.combinations(values, r).toList(), values + " r=" + r);
            }
        });
    }

    @Test
    void permutationsMatchTheReferenceOverEverySmallArray() {
        everyArray(5, 3, v -> {
            for (int r = 0; r <= v.length + 2; r++) {
                List<Integer> values = boxed(v);
                assertEquals(permsOf(values, r), Combinatorics.permutations(values, r).toList(), values + " r=" + r);
            }
        });
    }

    @Test
    void permutationsWithoutRAreEveryFullOrdering() {
        everyArray(5, 3, v -> {
            List<Integer> values = boxed(v);
            assertEquals(permsOf(values, values.size()), Combinatorics.permutations(values).toList(), values.toString());
        });
    }

    @Test
    void permutationsWithoutRLargerInput() {
        List<Integer> values = boxed(0, 1, 2, 3, 4, 5, 6);
        List<List<Integer>> all = Combinatorics.permutations(values).toList();
        assertEquals(5040, all.size());
        assertEquals(permsOf(values, 7), all);
        assertEquals(5040, new LinkedHashSet<>(all).size());
    }

    @Test
    void rOfZeroYieldsOneEmptySelection() {
        assertEquals(List.of(List.of()), Combinatorics.combinations(boxed(1, 2), 0).toList());
        assertEquals(List.of(List.of()), Combinatorics.permutations(boxed(1, 2), 0).toList());
        assertEquals(List.of(List.of()), Combinatorics.combinations(List.of(), 0).toList());
        assertEquals(List.of(List.of()), Combinatorics.permutations(List.of(), 0).toList());
        assertEquals(List.of(List.of()), Combinatorics.permutations(List.of()).toList());
    }

    @Test
    void rAboveTheSizeYieldsNothing() {
        assertEquals(List.of(), Combinatorics.combinations(boxed(1, 2), 3).toList());
        assertEquals(List.of(), Combinatorics.permutations(boxed(1, 2), 3).toList());
        assertEquals(List.of(), Combinatorics.combinations(List.of(), 1).toList());
        assertEquals(List.of(), Combinatorics.permutations(List.of(), 1).toList());
    }

    @Test
    void aNegativeRFailsAtTheCallNotAtTheFirstStep() {
        // The stream is never consumed, so only the call itself can raise.
        assertThrows(IllegalArgumentException.class, () -> Combinatorics.combinations(boxed(1, 2), -1));
        assertThrows(IllegalArgumentException.class, () -> Combinatorics.permutations(boxed(1, 2), -1));
        assertThrows(IllegalArgumentException.class, () -> Combinatorics.combinations(boxed(1, 2), Integer.MIN_VALUE));
        assertThrows(IllegalArgumentException.class, () -> Combinatorics.permutations(boxed(1, 2), Integer.MIN_VALUE));
        assertThrows(IllegalArgumentException.class, () -> Combinatorics.combinations(List.of(), -1));
    }

    @Test
    void anEnormousRIsAnEmptyStreamForPermutations() {
        assertEquals(0, Combinatorics.permutations(boxed(1, 2), Integer.MAX_VALUE).count());
    }

    @Test
    void anEnormousRIsAnEmptyStreamForCombinations() {
        assertEquals(0, Combinatorics.combinations(boxed(1, 2), Integer.MAX_VALUE).count());
        assertEquals(0, Combinatorics.combinations(List.of(), Integer.MAX_VALUE).count());
    }

    @Test
    void duplicatesAreNotEliminatedPositionsAreEnumerated() {
        assertEquals(List.of(List.of(1, 1), List.of(1, 2), List.of(1, 2)),
                Combinatorics.combinations(List.of(1, 1, 2), 2).toList());
        assertEquals(List.of(List.of(7, 7), List.of(7, 7)), Combinatorics.permutations(List.of(7, 7)).toList());
    }

    @Test
    void theOutputFollowsTheInputsOrderAndNeverSorts() {
        assertEquals(List.of(List.of(3, 1), List.of(3, 2), List.of(1, 2)),
                Combinatorics.combinations(List.of(3, 1, 2), 2).toList());
        assertEquals(List.of(3, 1), Combinatorics.permutations(List.of(3, 1, 2), 2).findFirst().orElseThrow());
    }

    @Test
    void generatorsLeaveTheInputAlone() {
        List<Integer> values = new ArrayList<>(List.of(3, 1, 2));
        Combinatorics.combinations(values, 2).toList();
        Combinatorics.permutations(values, 2).toList();
        Combinatorics.permutations(values).toList();
        assertEquals(List.of(3, 1, 2), values);
        assertEquals(3, Combinatorics.combinations(List.of(3, 1, 2), 2).toList().size(), "an immutable list is fine");
    }

    @Test
    void eachSelectionIsAFreshList() {
        List<List<Integer>> combos = Combinatorics.combinations(boxed(1, 2, 3), 2).toList();
        assertNotSame(combos.get(0), combos.get(1));
        assertEquals(List.of(List.of(1, 2), List.of(1, 3), List.of(2, 3)), combos);

        List<List<Integer>> perms = Combinatorics.permutations(boxed(1, 2, 3), 2).toList();
        assertNotSame(perms.get(0), perms.get(1));
        assertEquals(6, perms.size());
    }

    @Test
    void writingToOneSelectionDoesNotReachTheNext() {
        Stream<List<Integer>> combos = Combinatorics.combinations(boxed(1, 2, 3), 2);
        List<List<Integer>> seen = new ArrayList<>();
        combos.forEach(item -> {
            seen.add(new ArrayList<>(item));
            item.set(0, 99);
        });
        assertEquals(List.of(List.of(1, 2), List.of(1, 3), List.of(2, 3)), seen);

        Stream<List<Integer>> perms = Combinatorics.permutations(boxed(1, 2), 2);
        List<List<Integer>> seenPerms = new ArrayList<>();
        perms.forEach(item -> {
            seenPerms.add(new ArrayList<>(item));
            item.set(0, 99);
        });
        assertEquals(List.of(List.of(1, 2), List.of(2, 1)), seenPerms);
    }

    @Test
    void nothingIsReadBeforeTheFirstSelectionIsAskedFor() {
        CountingList<Integer> combosInput = new CountingList<>(boxed(1, 2, 3, 4));
        Stream<List<Integer>> combos = Combinatorics.combinations(combosInput, 2);
        assertEquals(0, combosInput.gets, "the call does no work on the elements");
        combos.close();

        CountingList<Integer> permsInput = new CountingList<>(boxed(1, 2, 3, 4));
        Combinatorics.permutations(permsInput, 2).close();
        Combinatorics.permutations(permsInput).close();
        assertEquals(0, permsInput.gets);
    }

    @Test
    void aLimitStopsTheWork() {
        CountingList<Integer> values = new CountingList<>(boxed(IntStream.range(0, 12).toArray()));
        List<List<Integer>> three = Combinatorics.combinations(values, 5).limit(3).toList();
        assertEquals(3, three.size());
        assertEquals(15, values.gets, "three selections of five");

        values.gets = 0;
        List<List<Integer>> two = Combinatorics.permutations(values, 4).limit(2).toList();
        assertEquals(2, two.size());
        assertEquals(8, values.gets, "two selections of four");

        values.gets = 0;
        Combinatorics.permutations(values).limit(1).toList();
        assertEquals(12, values.gets, "one full ordering");
    }

    @Test
    void sizesThatWouldExplodeStayLazy() {
        // C(2000, 1000) has about 600 digits and 2000! about 5700: only a lazy stream can answer here.
        List<Integer> many = new Virtual(2000);
        assertEquals(boxed(IntStream.range(0, 1000).toArray()),
                Combinatorics.combinations(many, 1000).findFirst().orElseThrow());
        assertEquals(boxed(IntStream.range(0, 2000).toArray()),
                Combinatorics.permutations(many).findFirst().orElseThrow());
        assertEquals(boxed(IntStream.range(0, 1000).toArray()),
                Combinatorics.permutations(many, 1000).findFirst().orElseThrow());
        assertEquals(5, Combinatorics.combinations(new Virtual(1 << 20), 1000).limit(5).count());
        assertEquals(5, Combinatorics.permutations(new Virtual(1 << 20), 1000).limit(5).count());
    }

    @Test
    void aStreamIsOneUseAndACallIsAFreshStart() {
        Stream<List<Integer>> stream = Combinatorics.combinations(boxed(1, 2), 1);
        assertEquals(2, stream.count());
        assertThrows(IllegalStateException.class, stream::count);
        assertEquals(2, Combinatorics.combinations(boxed(1, 2), 1).count());
    }

    // ------------------------------------------------- next and prev permutation

    private static int compareLex(int[] a, int[] b) {
        return Arrays.compare(a, b);
    }

    private static List<List<Integer>> sortedDistinctPerms(int[] values) {
        Set<List<Integer>> seen = new LinkedHashSet<>();
        permsOf(boxed(values), values.length).forEach(seen::add);
        List<List<Integer>> out = new ArrayList<>(seen);
        out.sort((a, b) -> compareLex(
                a.stream().mapToInt(x -> x).toArray(), b.stream().mapToInt(x -> x).toArray()));
        return out;
    }

    @Test
    void nextPermutationVisitsEachDistinctArrangementOnceAndWrapsAround() {
        everyArray(6, 3, v -> {
            int[] ascending = v.clone();
            Arrays.sort(ascending);
            List<Integer> values = boxed(ascending);
            List<List<Integer>> visited = new ArrayList<>();
            boolean more;
            do {
                visited.add(new ArrayList<>(values));
                more = Combinatorics.nextPermutation(values);
            } while (more);
            assertEquals(sortedDistinctPerms(v), visited, Arrays.toString(ascending));
            assertEquals(boxed(ascending), values, "wrapped around to ascending");
        });
    }

    @Test
    void prevPermutationVisitsEachDistinctArrangementOnceAndWrapsAround() {
        everyArray(6, 3, v -> {
            int[] ascending = v.clone();
            Arrays.sort(ascending);
            List<Integer> descending = boxed(ascending);
            Collections.reverse(descending);
            List<Integer> values = new ArrayList<>(descending);
            List<List<Integer>> visited = new ArrayList<>();
            boolean more;
            do {
                visited.add(new ArrayList<>(values));
                more = Combinatorics.prevPermutation(values);
            } while (more);
            List<List<Integer>> want = new ArrayList<>(sortedDistinctPerms(v));
            Collections.reverse(want);
            assertEquals(want, visited, Arrays.toString(ascending));
            assertEquals(descending, values, "wrapped around to descending");
        });
    }

    @Test
    void permutationsOfShortSequencesReturnFalseAndLeaveThemAlone() {
        List<Integer> empty = new ArrayList<>();
        assertFalse(Combinatorics.nextPermutation(empty));
        assertFalse(Combinatorics.prevPermutation(empty));
        assertTrue(empty.isEmpty());
        List<Integer> one = new ArrayList<>(List.of(5));
        assertFalse(Combinatorics.nextPermutation(one));
        assertFalse(Combinatorics.prevPermutation(one));
        assertEquals(List.of(5), one);
        // Immutable: there is nothing to write on these, so nothing may be written.
        assertFalse(Combinatorics.nextPermutation(List.<Integer>of()));
        assertFalse(Combinatorics.prevPermutation(List.of(1)));
    }

    @Test
    void permutationsOrderByCompareToAndAreInPlace() {
        List<String> words = new ArrayList<>(List.of("a", "b"));
        assertTrue(Combinatorics.nextPermutation(words));
        assertEquals(List.of("b", "a"), words);
        assertFalse(Combinatorics.nextPermutation(words));
        assertEquals(List.of("a", "b"), words);
        assertFalse(Combinatorics.prevPermutation(words));
        assertEquals(List.of("b", "a"), words);
        assertTrue(Combinatorics.prevPermutation(words));
        assertEquals(List.of("a", "b"), words);
    }

    @Test
    void permutationsTakeAListWithoutRandomAccess() {
        List<Integer> linked = new java.util.LinkedList<>(List.of(1, 2, 3));
        assertTrue(Combinatorics.nextPermutation(linked));
        assertEquals(List.of(1, 3, 2), linked);
        assertTrue(Combinatorics.prevPermutation(linked));
        assertEquals(List.of(1, 2, 3), linked);
    }

    @Test
    void permutationsOverTheLimitsOfTheType() {
        List<Integer> v = new ArrayList<>(List.of(Integer.MIN_VALUE, Integer.MAX_VALUE));
        assertTrue(Combinatorics.nextPermutation(v), "compareTo, no subtraction");
        assertEquals(List.of(Integer.MAX_VALUE, Integer.MIN_VALUE), v);
    }
}
