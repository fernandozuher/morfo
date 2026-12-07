package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedList;
import java.util.List;
import java.util.function.IntFunction;
import morfo.collections.Elements;
import org.junit.jupiter.api.Test;

/** Elements.at, every arm: docs/modules/collections.md, section at. */
class ElementsTest {

    private static void arm(IntFunction<Object> at, Object... expected) {
        int n = expected.length;
        for (int i = 0; i < n; i++) {
            assertEquals(expected[i], at.apply(i), "index " + i);
            assertEquals(expected[i], at.apply(i - n), "index " + (i - n));
        }
        for (int bad : new int[] {n, n + 1, -n - 1, -n - 2, Integer.MAX_VALUE, Integer.MIN_VALUE}) {
            assertOutOfRange(at, bad);
        }
    }

    private static void assertOutOfRange(IntFunction<Object> at, int index) {
        IndexOutOfBoundsException e = assertThrows(IndexOutOfBoundsException.class, () -> at.apply(index));
        assertNotNull(e.getMessage());
        assertTrue(e.getMessage().contains(Integer.toString(index)), "reported with the asked index: " + e.getMessage());
    }

    @Test
    void booleanArm() {
        boolean[] v = {true, false, false};
        arm(i -> Elements.at(v, i), true, false, false);
    }

    @Test
    void byteArm() {
        byte[] v = {Byte.MIN_VALUE, 0, Byte.MAX_VALUE};
        arm(i -> Elements.at(v, i), Byte.MIN_VALUE, (byte) 0, Byte.MAX_VALUE);
    }

    @Test
    void shortArm() {
        short[] v = {Short.MIN_VALUE, 0, Short.MAX_VALUE};
        arm(i -> Elements.at(v, i), Short.MIN_VALUE, (short) 0, Short.MAX_VALUE);
    }

    @Test
    void charArm() {
        char[] v = {'\0', 'x', '￿'};
        arm(i -> Elements.at(v, i), '\0', 'x', '￿');
    }

    @Test
    void intArm() {
        int[] v = {Integer.MIN_VALUE, 0, Integer.MAX_VALUE};
        arm(i -> Elements.at(v, i), Integer.MIN_VALUE, 0, Integer.MAX_VALUE);
    }

    @Test
    void longArm() {
        long[] v = {Long.MIN_VALUE, 0L, Long.MAX_VALUE};
        arm(i -> Elements.at(v, i), Long.MIN_VALUE, 0L, Long.MAX_VALUE);
    }

    @Test
    void floatArm() {
        float[] v = {Float.MIN_VALUE, -0.0f, Float.NaN, Float.POSITIVE_INFINITY};
        arm(i -> Elements.at(v, i), Float.MIN_VALUE, -0.0f, Float.NaN, Float.POSITIVE_INFINITY);
    }

    @Test
    void doubleArm() {
        double[] v = {Double.MAX_VALUE, -0.0, Double.NaN};
        arm(i -> Elements.at(v, i), Double.MAX_VALUE, -0.0, Double.NaN);
    }

    @Test
    void objectArrayArm() {
        String[] v = {"a", null, "c"};
        arm(i -> Elements.at(v, i), "a", null, "c");
    }

    @Test
    void listArmAnyList() {
        List<Integer> array = new ArrayList<>(List.of(1, 2, 3));
        arm(i -> Elements.at(array, i), 1, 2, 3);
        List<Integer> linked = new LinkedList<>(array);
        arm(i -> Elements.at(linked, i), 1, 2, 3);
        arm(i -> Elements.at(List.of(1, 2, 3), i), 1, 2, 3);
        arm(i -> Elements.at(Arrays.asList(1, null), i), 1, null);
    }

    @Test
    void returnsTheElementItself() {
        Object x = new Object();
        assertSame(x, Elements.at(new Object[] {x}, -1));
        assertSame(x, Elements.at(List.of(x), 0));
    }

    @Test
    void emptyIsAlwaysOutOfRangeNamingTheIndex() {
        IntFunction<?>[] empties = {
            i -> Elements.at(new boolean[0], i), i -> Elements.at(new byte[0], i),
            i -> Elements.at(new short[0], i), i -> Elements.at(new char[0], i),
            i -> Elements.at(new int[0], i), i -> Elements.at(new long[0], i),
            i -> Elements.at(new float[0], i), i -> Elements.at(new double[0], i),
            i -> Elements.at(new Object[0], i), i -> Elements.at(List.of(), i),
        };
        for (IntFunction<?> at : empties) {
            for (int index : new int[] {0, -1, 5, -5}) {
                assertOutOfRange(at::apply, index);
            }
        }
    }

    @Test
    void readingDoesNotWrite() {
        int[] v = {1, 2, 3};
        Elements.at(v, -1);
        assertEquals(List.of(1, 2, 3), Arrays.stream(v).boxed().toList());
        Elements.at(List.of(1, 2), -2);
    }

    @Test
    void theSignatureIsSignedIndexedAndNeverLazy() throws Exception {
        int arms = 0;
        for (Method m : Elements.class.getDeclaredMethods()) {
            if (!m.getName().equals("at")) {
                continue;
            }
            arms++;
            assertEquals(int.class, m.getParameterTypes()[1], m.toString());
            assertFalse(m.getParameterTypes()[0] == Iterable.class, m.toString());
        }
        assertEquals(10, arms);
    }
}
