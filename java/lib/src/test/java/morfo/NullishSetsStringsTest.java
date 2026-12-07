package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotSame;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.math.BigDecimal;
import java.math.BigInteger;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collection;
import java.util.Date;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;
import morfo.nullish.OrIfFalsy;
import morfo.nullish.OrIfNull;
import morfo.sets.Sets;
import morfo.strings.Strings;
import org.junit.jupiter.api.Test;

/** docs/modules/nullish.md, sets.md and strings.md. */
class NullishSetsStringsTest {

    // ----------------------------------------------------------------- orIfNull

    @Test
    void orIfNullSkipsOnlyNull() {
        assertEquals(0, OrIfNull.orIfNull(null, 0, 10));
        assertEquals("", OrIfNull.orIfNull(null, "", "hi"));
        assertEquals(42, OrIfNull.orIfNull(null, null, 42));
        assertEquals(false, OrIfNull.orIfNull(false, true));
    }

    @Test
    void orIfNullAllNullOrNoArguments() {
        assertNull(OrIfNull.orIfNull((Object) null));
        assertNull(OrIfNull.orIfNull(null, null));
        assertNull(OrIfNull.orIfNull());
    }

    @Test
    void orIfNullReturnsTheArgumentItself() {
        Object x = new Object();
        assertSame(x, OrIfNull.orIfNull(null, x, new Object()));
    }

    // ---------------------------------------------------------------- orIfFalsy

    private static void falsy(Object value) {
        Object last = "last";
        assertEquals("fallback", OrIfFalsy.orIfFalsy(value, "fallback"), String.valueOf(value));
        assertSame(last, OrIfFalsy.orIfFalsy(value, last));
    }

    private static void truthy(Object value) {
        assertSame(value, OrIfFalsy.orIfFalsy(value, "fallback"), String.valueOf(value));
    }

    @Test
    void theFalsySetOfScalars() {
        falsy(null);
        falsy(false);
        falsy((byte) 0);
        falsy((short) 0);
        falsy(0);
        falsy(0L);
        falsy(0f);
        falsy(0.0);
        falsy(-0.0);
        falsy(-0f);
        falsy("");
        falsy(BigInteger.ZERO);
        falsy(new BigDecimal("0.00"));
        falsy(new BigDecimal("0E+10"));
        falsy(new AtomicInteger(0));
        falsy(new AtomicLong(0));
        // A char is an integral type: NUL is its zero.
        falsy('\0');
    }

    @Test
    void aCharacterThatIsNotNulIsTruthy() {
        truthy('a');
        truthy(' ');
        truthy('0');
        assertEquals('x', OrIfFalsy.orIfFalsy('\0', 'x'));
    }

    @Test
    void theFalsySetOfContainers() {
        falsy(new ArrayList<Integer>());
        falsy(List.of());
        falsy(new HashSet<String>());
        falsy(new HashMap<String, String>());
        falsy(Map.of());
        falsy(new ArrayDeque<Integer>());
        falsy(new int[0]);
        falsy(new long[0]);
        falsy(new double[0]);
        falsy(new boolean[0]);
        falsy(new char[0]);
        falsy(new byte[0]);
        falsy(new short[0]);
        falsy(new float[0]);
        falsy(new String[0]);
    }

    @Test
    void everythingElseIsTruthy() {
        truthy(true);
        truthy((byte) 1);
        truthy((short) -1);
        truthy(1);
        truthy(1L);
        truthy(0.5f);
        truthy(1.5);
        truthy(Float.MIN_VALUE);
        truthy(Double.MIN_VALUE);
        truthy(Double.NaN);
        truthy(Float.NaN);
        truthy(Double.POSITIVE_INFINITY);
        truthy("0");
        truthy(" ");
        truthy("false");
        truthy(new Date());
        truthy(new Object());
        truthy(new int[1]);
        truthy(new String[] {""});
        truthy(new ArrayList<>(List.of(0)));
        truthy(Map.of("k", 0));
        truthy(Set.of(0));
    }

    @Test
    void bigNumbersAreJudgedBySignAndNotByADoubleThatRounds() {
        truthy(BigInteger.ONE.shiftLeft(2000));
        truthy(BigDecimal.ONE.scaleByPowerOfTen(-400));
        truthy(BigDecimal.ONE.negate().scaleByPowerOfTen(400));
    }

    @Test
    void orIfFalsyTakesTheFirstTruthyInOrder() {
        assertEquals(10, OrIfFalsy.orIfFalsy(0, 10));
        assertEquals("default", OrIfFalsy.orIfFalsy("", "default"));
        assertEquals(true, OrIfFalsy.orIfFalsy(false, true));
        assertEquals(3, OrIfFalsy.orIfFalsy(0, 0, 3, 4));
        assertEquals(List.of(1, 2), OrIfFalsy.orIfFalsy(List.of(), List.of(1, 2)));
        assertEquals(7, OrIfFalsy.orIfFalsy(7));
    }

    @Test
    void orIfFalsyAllFalsyReturnsTheCallersLastOne() {
        Collection<Integer> first = new ArrayList<>();
        Collection<Integer> last = new ArrayList<>();
        assertSame(last, OrIfFalsy.orIfFalsy(first, last));
        assertEquals(0L, OrIfFalsy.<Object>orIfFalsy(false, 0L));
        assertEquals("", OrIfFalsy.orIfFalsy(""));
        assertNull(OrIfFalsy.orIfFalsy((String) null));
        assertNull(OrIfFalsy.orIfFalsy("", null));
    }

    @Test
    void orIfFalsyNoArgumentsIsNull() {
        assertNull(OrIfFalsy.orIfFalsy());
    }

    // --------------------------------------------------------------------- Sets

    @Test
    void symmetricDifferenceHoldsWhatIsInExactlyOne() {
        assertEquals(Set.of(1, 3), Sets.symmetricDifference(Set.of(1, 2), Set.of(2, 3)));
        assertEquals(Set.of(), Sets.symmetricDifference(Set.of(1), Set.of(1)));
        assertEquals(Set.of(), Sets.symmetricDifference(Set.of(), Set.of()));
    }

    @Test
    void symmetricDifferenceWithAnEmptyInputCopiesTheOther() {
        Set<Integer> s = new HashSet<>(Set.of(1, 2));
        Set<Integer> left = Sets.symmetricDifference(s, Set.of());
        assertEquals(s, left);
        assertNotSame(s, left);
        left.add(9);
        assertEquals(Set.of(1, 2), s);
        Set<Integer> right = Sets.symmetricDifference(Set.of(), s);
        assertEquals(s, right);
        assertNotSame(s, right);
    }

    @Test
    void symmetricDifferenceNeverWritesToAnInput() {
        Set<Integer> a = new HashSet<>(Set.of(1, 2));
        Set<Integer> b = new HashSet<>(Set.of(2, 3));
        Sets.symmetricDifference(a, b);
        assertEquals(Set.of(1, 2), a);
        assertEquals(Set.of(2, 3), b);
        // Set.of is immutable, so a write would throw.
        assertEquals(Set.of(1), Sets.symmetricDifference(Set.of(1), Set.of()));
    }

    @Test
    void symmetricDifferenceReturnsAHashSetOfACommonSupertype() {
        Set<Number> out = Sets.symmetricDifference(Set.of(1), Set.of(2.5));
        assertEquals(Set.of(1, 2.5), out);
        assertEquals(HashSet.class, out.getClass());
    }

    @Test
    void symmetricDifferenceHoldsANull() {
        Set<String> a = new HashSet<>();
        a.add(null);
        Set<String> out = Sets.symmetricDifference(a, Set.of("x"));
        assertTrue(out.contains(null));
        assertTrue(out.contains("x"));
        assertEquals(2, out.size());
    }

    // ------------------------------------------------------------------ Strings

    @Test
    void countSubstringNonOverlapping() {
        assertEquals(1, Strings.countSubstring("aaa", "aa"));
        assertEquals(2, Strings.countSubstring("aaaa", "aa"));
        assertEquals(2, Strings.countSubstring("abcab", "ab"));
        assertEquals(0, Strings.countSubstring("abc", "x"));
        assertEquals(1, Strings.countSubstring("abc", "abc"));
    }

    @Test
    void countSubstringEdgeArguments() {
        assertEquals(0, Strings.countSubstring("abc", ""));
        assertEquals(0, Strings.countSubstring("", ""));
        assertEquals(0, Strings.countSubstring("ab", "abc"));
        assertEquals(0, Strings.countSubstring("", "a"));
    }

    @Test
    void countSubstringTakesALiteralNotARegex() {
        assertEquals(1, Strings.countSubstring("a.b", "."));
        assertEquals(2, Strings.countSubstring("a+a+", "a+"));
    }

    @Test
    void countSubstringCountsCodeUnits() {
        String clef = "𝄞";
        assertEquals(2, Strings.countSubstring(clef + clef, "\uD834"), "half a surrogate pair is a unit");
        assertEquals(2, Strings.countSubstring(clef + clef, clef));
    }

    @Test
    void countSubstringOverALongString() {
        assertEquals(1_000_000, Strings.countSubstring("ab".repeat(1_000_000), "ab"));
        assertEquals(500_000, Strings.countSubstring("a".repeat(1_000_001), "aa"));
    }

    @Test
    void withCharAtReplacesOnePosition() {
        assertEquals("Mello", Strings.withCharAt("hello", 0, 'M'));
        assertEquals("hellO", Strings.withCharAt("hello", 4, 'O'));
        assertEquals("heLlo", Strings.withCharAt("hello", 2, 'L'));
        assertEquals("x", Strings.withCharAt("a", 0, 'x'));
    }

    @Test
    void withCharAtIndexIsAnError() {
        for (int i : new int[] {-1, 5, Integer.MIN_VALUE, Integer.MAX_VALUE}) {
            assertThrows(StringIndexOutOfBoundsException.class, () -> Strings.withCharAt("hello", i, 'x'));
        }
        assertThrows(StringIndexOutOfBoundsException.class, () -> Strings.withCharAt("", 0, 'x'));
    }

    @Test
    void withCharAtLeavesTheOriginalAndReturnsANewString() {
        String s = "hello";
        String out = Strings.withCharAt(s, 0, 'M');
        assertEquals("hello", s);
        assertNotSame(s, out);
        String same = Strings.withCharAt(s, 0, 'h');
        assertEquals(s, same);
        assertNotSame(s, same);
    }

    @Test
    void withCharAtIndexesCharsNotCodePoints() {
        String clef = "𝄞";
        assertEquals("x\uDD1E", Strings.withCharAt(clef, 0, 'x'));
        assertEquals("\uD834x", Strings.withCharAt(clef, 1, 'x'));
        assertEquals("𝄞!", Strings.withCharAt(clef + "?", 2, '!'));
    }

    @Test
    void withCharAtPassesAnyChar() {
        assertEquals("\0", Strings.withCharAt("a", 0, '\0'));
        assertEquals("￿", Strings.withCharAt("a", 0, '￿'));
        assertFalse(Strings.withCharAt("é", 0, 'e').isEmpty());
    }
}
