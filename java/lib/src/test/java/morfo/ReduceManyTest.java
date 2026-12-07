package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotEquals;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.BiFunction;
import java.util.stream.Stream;
import morfo.collections.Counter;
import morfo.collections.ReduceMany;
import morfo.collections.Reduced2;
import morfo.collections.Reduced3;
import morfo.collections.Reduced4;
import morfo.collections.Reduced5;
import morfo.collections.Reduced6;
import morfo.collections.Reduced7;
import morfo.collections.Reduced8;
import org.junit.jupiter.api.Test;

/** ReduceMany.of at every arity, the Reduced records, and Counter: docs/modules/collections.md. */
class ReduceManyTest {

    private static final BiFunction<Integer, Integer, Integer> SUM = Integer::sum;
    private static final BiFunction<String, Integer, String> JOIN = (s, x) -> s + x;
    private static final BiFunction<Long, Integer, Long> PRODUCT = (p, x) -> p * x;
    private static final BiFunction<List<Integer>, Integer, List<Integer>> COLLECT = (l, x) -> {
        List<Integer> next = new ArrayList<>(l);
        next.add(x);
        return next;
    };
    private static final BiFunction<Double, Integer, Double> HALVES = (d, x) -> d + x / 2.0;
    private static final BiFunction<Boolean, Integer, Boolean> ANY_EVEN = (b, x) -> b || x % 2 == 0;
    private static final BiFunction<Character, Integer, Character> LAST_DIGIT = (c, x) -> (char) ('0' + x);
    private static final BiFunction<Integer, Integer, Integer> MAX = Math::max;

    private static Stream<Integer> oneTwoThree() {
        return Stream.of(1, 2, 3);
    }

    @Test
    void twoFolds() {
        Reduced2<Integer, String> r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "");
        assertEquals(6, r.a());
        assertEquals("123", r.b());
    }

    @Test
    void threeFolds() {
        Reduced3<Integer, String, Long> r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "", PRODUCT, 1L);
        assertEquals(new Reduced3<>(6, "123", 6L), r);
    }

    @Test
    void fourFolds() {
        var r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "", PRODUCT, 1L, COLLECT, List.of());
        assertEquals(new Reduced4<>(6, "123", 6L, List.of(1, 2, 3)), r);
    }

    @Test
    void fiveFolds() {
        var r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "", PRODUCT, 1L, COLLECT, List.of(), HALVES, 0.0);
        assertEquals(new Reduced5<>(6, "123", 6L, List.of(1, 2, 3), 3.0), r);
    }

    @Test
    void sixFolds() {
        var r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "", PRODUCT, 1L, COLLECT, List.of(), HALVES, 0.0,
                ANY_EVEN, false);
        assertEquals(new Reduced6<>(6, "123", 6L, List.of(1, 2, 3), 3.0, true), r);
    }

    @Test
    void sevenFolds() {
        var r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "", PRODUCT, 1L, COLLECT, List.of(), HALVES, 0.0,
                ANY_EVEN, false, LAST_DIGIT, '?');
        assertEquals(new Reduced7<>(6, "123", 6L, List.of(1, 2, 3), 3.0, true, '3'), r);
    }

    @Test
    void eightFolds() {
        var r = ReduceMany.of(oneTwoThree(), SUM, 0, JOIN, "", PRODUCT, 1L, COLLECT, List.of(), HALVES, 0.0,
                ANY_EVEN, false, LAST_DIGIT, '?', MAX, Integer.MIN_VALUE);
        assertEquals(new Reduced8<>(6, "123", 6L, List.of(1, 2, 3), 3.0, true, '3', 3), r);
    }

    @Test
    void emptyInputReturnsTheSeedsThemselvesAtEveryArity() {
        Integer a = 1000;
        String b = new String("seed");
        Long c = 7000L;
        List<Integer> d = new ArrayList<>();
        Double e = 2.5;
        Boolean f = Boolean.TRUE;
        Character g = 'g';
        Integer h = 2000;
        var r2 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b);
        assertSame(a, r2.a());
        assertSame(b, r2.b());
        var r3 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b, PRODUCT, c);
        assertSame(c, r3.c());
        var r4 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b, PRODUCT, c, COLLECT, d);
        assertSame(d, r4.d());
        var r5 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b, PRODUCT, c, COLLECT, d, HALVES, e);
        assertSame(e, r5.e());
        var r6 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b, PRODUCT, c, COLLECT, d, HALVES, e, ANY_EVEN, f);
        assertSame(f, r6.f());
        var r7 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b, PRODUCT, c, COLLECT, d, HALVES, e, ANY_EVEN, f,
                LAST_DIGIT, g);
        assertSame(g, r7.g());
        var r8 = ReduceMany.of(Stream.<Integer>empty(), SUM, a, JOIN, b, PRODUCT, c, COLLECT, d, HALVES, e, ANY_EVEN, f,
                LAST_DIGIT, g, MAX, h);
        assertSame(h, r8.h());
    }

    @Test
    void aSeedMayBeNull() {
        var r = ReduceMany.of(Stream.<Integer>empty(), SUM, null, JOIN, null);
        assertNull(r.a());
        assertNull(r.b());
    }

    @Test
    void anEightFoldRunAppliesFoldsInArgumentOrderOnEachElement() {
        List<String> log = new ArrayList<>();
        BiFunction<Integer, Integer, Integer> a = logged(log, "a");
        BiFunction<Integer, Integer, Integer> b = logged(log, "b");
        BiFunction<Integer, Integer, Integer> c = logged(log, "c");
        BiFunction<Integer, Integer, Integer> d = logged(log, "d");
        BiFunction<Integer, Integer, Integer> e = logged(log, "e");
        BiFunction<Integer, Integer, Integer> f = logged(log, "f");
        BiFunction<Integer, Integer, Integer> g = logged(log, "g");
        BiFunction<Integer, Integer, Integer> h = logged(log, "h");
        ReduceMany.of(Stream.of(10, 20), a, 0, b, 0, c, 0, d, 0, e, 0, f, 0, g, 0, h, 0);
        assertEquals(List.of("a10", "b10", "c10", "d10", "e10", "f10", "g10", "h10",
                "a20", "b20", "c20", "d20", "e20", "f20", "g20", "h20"), log);
    }

    @Test
    void everyArityRunsItsFoldsInOrder() {
        List<String> log = new ArrayList<>();
        BiFunction<Integer, Integer, Integer> a = logged(log, "a");
        BiFunction<Integer, Integer, Integer> b = logged(log, "b");
        BiFunction<Integer, Integer, Integer> c = logged(log, "c");
        BiFunction<Integer, Integer, Integer> d = logged(log, "d");
        BiFunction<Integer, Integer, Integer> e = logged(log, "e");
        BiFunction<Integer, Integer, Integer> f = logged(log, "f");
        BiFunction<Integer, Integer, Integer> g = logged(log, "g");
        Stream<Integer> s = Stream.of(1);
        ReduceMany.of(s, a, 0, b, 0);
        assertEquals(List.of("a1", "b1"), log);
        log.clear();
        ReduceMany.of(Stream.of(1), a, 0, b, 0, c, 0);
        assertEquals(List.of("a1", "b1", "c1"), log);
        log.clear();
        ReduceMany.of(Stream.of(1), a, 0, b, 0, c, 0, d, 0);
        assertEquals(List.of("a1", "b1", "c1", "d1"), log);
        log.clear();
        ReduceMany.of(Stream.of(1), a, 0, b, 0, c, 0, d, 0, e, 0);
        assertEquals(List.of("a1", "b1", "c1", "d1", "e1"), log);
        log.clear();
        ReduceMany.of(Stream.of(1), a, 0, b, 0, c, 0, d, 0, e, 0, f, 0);
        assertEquals(List.of("a1", "b1", "c1", "d1", "e1", "f1"), log);
        log.clear();
        ReduceMany.of(Stream.of(1), a, 0, b, 0, c, 0, d, 0, e, 0, f, 0, g, 0);
        assertEquals(List.of("a1", "b1", "c1", "d1", "e1", "f1", "g1"), log);
    }

    private static BiFunction<Integer, Integer, Integer> logged(List<String> log, String name) {
        return (acc, x) -> {
            log.add(name + x);
            return acc + x;
        };
    }

    @Test
    void theFoldIsALeftFold() {
        BiFunction<String, String, String> leftNested = (acc, x) -> "(" + acc + x + ")";
        var r = ReduceMany.of(Stream.of("a", "b"), leftNested, "", leftNested, "_");
        assertEquals("((a)b)", r.a());
        assertEquals("((_a)b)", r.b());
    }

    @Test
    void aOnceOnlyStreamIsConsumedExactlyOnceAndLazily() {
        AtomicInteger pulls = new AtomicInteger();
        Stream<Integer> lazy = Stream.iterate(1, x -> x + 1).limit(5).peek(x -> pulls.incrementAndGet());
        var r = ReduceMany.of(lazy, SUM, 0, MAX, Integer.MIN_VALUE);
        assertEquals(15, r.a());
        assertEquals(5, r.b());
        assertEquals(5, pulls.get(), "one traversal");
        assertThrows(IllegalStateException.class, lazy::iterator, "the stream was consumed");
    }

    @Test
    void anElementGoesToEveryFold() {
        List<Integer> seenByA = new ArrayList<>();
        List<Integer> seenByB = new ArrayList<>();
        ReduceMany.of(Stream.of(1, 2),
                (Integer acc, Integer x) -> {
                    seenByA.add(x);
                    return acc;
                }, 0,
                (Integer acc, Integer x) -> {
                    seenByB.add(x);
                    return acc;
                }, 0);
        assertEquals(List.of(1, 2), seenByA);
        assertEquals(List.of(1, 2), seenByB);
    }

    @Test
    void reducedRecordsReadPositionally() {
        var r2 = new Reduced2<>(1, "b");
        assertEquals(1, r2.a());
        assertEquals("b", r2.b());
        var r3 = new Reduced3<>(1, 2, 3);
        assertEquals(3, r3.c());
        var r4 = new Reduced4<>(1, 2, 3, 4);
        assertEquals(4, r4.d());
        var r5 = new Reduced5<>(1, 2, 3, 4, 5);
        assertEquals(5, r5.e());
        var r6 = new Reduced6<>(1, 2, 3, 4, 5, 6);
        assertEquals(6, r6.f());
        var r7 = new Reduced7<>(1, 2, 3, 4, 5, 6, 7);
        assertEquals(7, r7.g());
        var r8 = new Reduced8<>(1, 2, 3, 4, 5, 6, 7, 8);
        assertEquals(1, r8.a());
        assertEquals(2, r8.b());
        assertEquals(3, r8.c());
        assertEquals(4, r8.d());
        assertEquals(5, r8.e());
        assertEquals(6, r8.f());
        assertEquals(7, r8.g());
        assertEquals(8, r8.h());
    }

    @Test
    void reducedRecordsAreValuesAndDestructure() {
        assertEquals(new Reduced2<>(1, 2), new Reduced2<>(1, 2));
        assertEquals(new Reduced2<>(1, 2).hashCode(), new Reduced2<>(1, 2).hashCode());
        assertNotEquals(new Reduced2<>(1, 2), new Reduced2<>(2, 1));
        assertNotEquals(new Reduced8<>(1, 2, 3, 4, 5, 6, 7, 8), new Reduced8<>(1, 2, 3, 4, 5, 6, 7, 9));
        assertTrue(new Reduced3<>(1, 2, 3).toString().contains("c=3"));
        Object any = new Reduced3<>(1, "x", 2.5);
        if (any instanceof Reduced3<?, ?, ?>(Integer a, String b, Double c)) {
            assertEquals(1, a);
            assertEquals("x", b);
            assertEquals(2.5, c);
        } else {
            assertFalse(true, "the pattern did not match");
        }
        Object eight = new Reduced8<>(1, 2, 3, 4, 5, 6, 7, 8);
        assertTrue(eight instanceof Reduced8<?, ?, ?, ?, ?, ?, ?, ?>(var a, var b, var c, var d, var e, var f, var g, Integer h) && h == 8);
    }

    // ---------------------------------------------------------------- Counter

    @Test
    void counterCounts() {
        assertEquals(Map.of(1, 2, 2, 1), Counter.of(List.of(1, 2, 1)));
        assertEquals(Map.of(), Counter.of(List.<String>of()));
    }

    @Test
    void counterTakesAnyIterableAndKeepsNull() {
        assertEquals(Map.of("a", 2), Counter.of(TestSupport.once("a", "a")));
        Map<String, Integer> withNull = Counter.of(java.util.Arrays.asList(null, "a", null));
        assertEquals(2, withNull.get(null));
        assertEquals(1, withNull.get("a"));
    }

    @Test
    void counterUsesTheHostsEquality() {
        Map<Double, Integer> counts = Counter.of(List.of(Double.NaN, Double.NaN, 0.0, -0.0));
        assertEquals(2, counts.get(Double.NaN));
        assertEquals(1, counts.get(0.0));
        assertEquals(1, counts.get(-0.0));
    }
}
