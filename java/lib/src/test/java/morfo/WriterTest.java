package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Iterator;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.stream.Collectors;
import java.util.stream.IntStream;
import java.util.stream.Stream;
import morfo.io.Writer;
import org.junit.jupiter.api.Test;

/** Writer.print and println, every overload, through System.out: docs/modules/io-output.md. */
class WriterTest {

    private static final String NL = System.lineSeparator();

    /** Runs body with System.out captured, in a stream whose size can be read mid-call. */
    private static final class Capture implements AutoCloseable {
        private final PrintStream original = System.out;
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();

        Capture() {
            System.setOut(new PrintStream(bytes, true, StandardCharsets.UTF_8));
        }

        int size() {
            return bytes.size();
        }

        String text() {
            return bytes.toString(StandardCharsets.UTF_8);
        }

        @Override
        public void close() {
            System.setOut(original);
        }
    }

    private static String captured(Runnable body) {
        try (Capture capture = new Capture()) {
            body.run();
            System.out.flush();
            return capture.text();
        }
    }

    // ------------------------------------------------------------------- print

    @Test
    void printCollectionWithSeparator() {
        assertEquals("1, 2, 3" + NL, captured(() -> Writer.print(List.of(1, 2, 3), ", ")));
        assertEquals("a" + NL, captured(() -> Writer.print(List.of("a"), "--")));
    }

    @Test
    void printCollectionDefaultSpace() {
        assertEquals("1 2 3" + NL, captured(() -> Writer.print(List.of(1, 2, 3))));
    }

    @Test
    void printAcceptsAnyCollectionAndAnyElement() {
        assertEquals("b a" + NL, captured(() -> Writer.print(new LinkedHashSet<>(List.of("b", "a")))));
        assertEquals("1 2" + NL, captured(() -> Writer.print(new ArrayDeque<>(List.of(1, 2)))));
        assertEquals("[1] [2]" + NL, captured(() -> Writer.print(List.of(List.of(1), List.of(2)))));
        assertEquals("null" + NL, captured(() -> Writer.print(new ArrayList<>(Arrays.asList((Object) null)))));
    }

    @Test
    void printIntArms() {
        int[] v = {Integer.MIN_VALUE, 0, Integer.MAX_VALUE};
        assertEquals("-2147483648 0 2147483647" + NL, captured(() -> Writer.print(v)));
        assertEquals("-2147483648,0,2147483647" + NL, captured(() -> Writer.print(v, ",")));
    }

    @Test
    void printLongArms() {
        long[] v = {Long.MIN_VALUE, 0, Long.MAX_VALUE};
        assertEquals("-9223372036854775808 0 9223372036854775807" + NL, captured(() -> Writer.print(v)));
        assertEquals("-9223372036854775808::0::9223372036854775807" + NL, captured(() -> Writer.print(v, "::")));
    }

    @Test
    void printFloatArms() {
        float[] v = {1.5f, Float.MIN_VALUE, Float.NaN, Float.POSITIVE_INFINITY, -0.0f};
        String least = "0." + "0".repeat(44) + "1";
        assertEquals("1.5 " + least + " NaN Infinity -0" + NL, captured(() -> Writer.print(v)));
        assertEquals("1.5|" + least + "|NaN|Infinity|-0" + NL, captured(() -> Writer.print(v, "|")));
    }

    @Test
    void printDoubleArms() {
        double[] v = {0.1, Double.MIN_VALUE, Double.NaN, Double.NEGATIVE_INFINITY, -0.0};
        String least = "0." + "0".repeat(323) + "5";
        assertEquals("0.1 " + least + " NaN -Infinity -0" + NL, captured(() -> Writer.print(v)));
        assertEquals("0.1|" + least + "|NaN|-Infinity|-0" + NL, captured(() -> Writer.print(v, "|")));
    }

    @Test
    void printSeparators() {
        assertEquals("123" + NL, captured(() -> Writer.print(new int[] {1, 2, 3}, "")));
        assertEquals("1\n2" + NL, captured(() -> Writer.print(new int[] {1, 2}, "\n")));
        assertEquals("1éé2" + NL, captured(() -> Writer.print(new int[] {1, 2}, "éé")));
    }

    @Test
    void printEmptyInputIsOneEmptyLine() {
        assertEquals(NL, captured(() -> Writer.print(List.of())));
        assertEquals(NL, captured(() -> Writer.print(List.of(), ",")));
        assertEquals(NL, captured(() -> Writer.print(new int[0])));
        assertEquals(NL, captured(() -> Writer.print(new int[0], ",")));
        assertEquals(NL, captured(() -> Writer.print(new long[0])));
        assertEquals(NL, captured(() -> Writer.print(new long[0], ",")));
        assertEquals(NL, captured(() -> Writer.print(new float[0])));
        assertEquals(NL, captured(() -> Writer.print(new float[0], ",")));
        assertEquals(NL, captured(() -> Writer.print(new double[0])));
        assertEquals(NL, captured(() -> Writer.print(new double[0], ",")));
    }

    @Test
    void printLeavesTheInputAlone() {
        int[] v = {1, 2};
        captured(() -> Writer.print(v));
        assertEquals(1, v[0]);
        assertEquals(2, v[1]);
    }

    // ----------------------------------------------------------------- println

    @Test
    void printlnIterable() {
        assertEquals("1\n2\n", captured(() -> Writer.println(List.of(1, 2))));
        assertEquals("a\nb\n", captured(() -> Writer.println(new LinkedHashSet<>(List.of("a", "b")))));
    }

    @Test
    void printlnIterableTakesALazySource() {
        Iterable<Integer> lazy = () -> Stream.iterate(1, x -> x + 1).limit(3).iterator();
        assertEquals("1\n2\n3\n", captured(() -> Writer.println(lazy)));
    }

    @Test
    void printlnPrimitiveArms() {
        assertEquals("-2147483648\n2147483647\n", captured(() -> Writer.println(new int[] {Integer.MIN_VALUE, Integer.MAX_VALUE})));
        assertEquals("-9223372036854775808\n9223372036854775807\n", captured(() -> Writer.println(new long[] {Long.MIN_VALUE, Long.MAX_VALUE})));
        assertEquals("1.5\nNaN\n0." + "0".repeat(44) + "1\n", captured(() -> Writer.println(new float[] {1.5f, Float.NaN, Float.MIN_VALUE})));
        assertEquals("0.1\n-Infinity\n0." + "0".repeat(323) + "5\n", captured(() -> Writer.println(new double[] {0.1, Double.NEGATIVE_INFINITY, Double.MIN_VALUE})));
    }

    @Test
    void printlnEmptyInputPrintsNothing() {
        assertEquals("", captured(() -> Writer.println(List.of())));
        assertEquals("", captured(() -> Writer.println(new int[0])));
        assertEquals("", captured(() -> Writer.println(new long[0])));
        assertEquals("", captured(() -> Writer.println(new float[0])));
        assertEquals("", captured(() -> Writer.println(new double[0])));
    }

    @Test
    void printlnIsPrintWithANewlineSeparatorAndATrailingOne() {
        assertEquals("1\n2\n", captured(() -> Writer.println(new int[] {1, 2})));
        assertEquals("1\n2" + NL, captured(() -> Writer.print(new int[] {1, 2}, "\n")));
    }

    @Test
    void printlnKeepsEveryLineAcrossTheBufferBoundary() {
        int n = 100_000;
        int[] values = IntStream.range(0, n).toArray();
        String want = Arrays.stream(values).mapToObj(i -> i + "\n").collect(Collectors.joining());
        assertEquals(want, captured(() -> Writer.println(values)));
        assertEquals(want, captured(() -> Writer.println(Arrays.stream(values).asLongStream().toArray())));
        assertEquals(want, captured(() -> Writer.println(Arrays.stream(values).boxed().toList())));
        assertEquals(want, captured(() -> Writer.println(Arrays.stream(values).asDoubleStream().toArray())));
        float[] floats = new float[n];
        for (int i = 0; i < n; i++) {
            floats[i] = i;
        }
        assertEquals(want, captured(() -> Writer.println(floats)));
    }

    @Test
    void printlnIsBufferedThenDrainedAroundTheBuffersSize() {
        int lineBytes = 10;
        int lines = 10_000; // 100 KB, past the 64 KB buffer.
        int[] sizeAtStart = new int[1];
        int[] sizeAfterBuffer = new int[1];
        try (Capture capture = new Capture()) {
            Iterable<String> source = () -> new Iterator<>() {
                private int i;

                @Override
                public boolean hasNext() {
                    return i < lines;
                }

                @Override
                public String next() {
                    i++;
                    if (i == 200) {
                        sizeAtStart[0] = capture.size();
                    }
                    if (i == 7000) { // 70 KB already handed over.
                        sizeAfterBuffer[0] = capture.size();
                    }
                    return "x".repeat(lineBytes - 1);
                }
            };
            Writer.println(source);
            assertEquals(lines * lineBytes, capture.size(), "nothing is left pending when the call returns");
        }
        assertEquals(0, sizeAtStart[0], "under the buffer's size nothing is written");
        assertTrue(sizeAfterBuffer[0] >= 1 << 16, "a chunk was pushed on before the source ended");
    }

    @Test
    void printlnInterleavesWithTheCallersOwnPrinting() {
        String out = captured(() -> {
            System.out.println("before");
            Writer.println(new int[] {1});
            System.out.println("between");
            Writer.println(List.of(2));
            System.out.println("after");
        });
        assertEquals("before" + NL + "1\nbetween" + NL + "2\nafter" + NL, out);
    }

    @Test
    void writersFollowSystemOutAtEachCall() {
        // Writer holds no captured stream: a swap of System.out reaches it, unlike Reader's stdin.
        String first = captured(() -> Writer.print(List.of(1)));
        String second = captured(() -> Writer.println(List.of(2)));
        assertEquals("1" + NL, first);
        assertEquals("2\n", second);
    }

    // ---------------------------------------------------------- floating point

    // "A floating-point element reads back": the shortest decimal text that
    // reads back as the same value, with no exponent. Double.toString turns to
    // "1.0E7" at ten million and keeps a ".0" on every whole number.

    @Test
    void aDoubleIsWrittenWithNoExponentAndNoTrailingZero() {
        assertEquals("1234567 123456789.125" + NL, captured(() -> Writer.print(new double[] {1234567.0, 123456789.125})));
        assertEquals("0.1 0.30000000000000004 0.3333333333333333" + NL,
            captured(() -> Writer.print(new double[] {0.1, 0.1 + 0.2, 1.0 / 3.0})));
        assertEquals("1.5 2 -3 100 0" + NL, captured(() -> Writer.print(new double[] {1.5, 2.0, -3.0, 100.0, 0.0})));
        assertEquals("10000000, 1000000000000000000000, 0.0000001, 0.001, 0.00012" + NL,
            captured(() -> Writer.print(new double[] {1e7, 1e21, 1e-7, 1e-3, 1.2e-4}, ", ")));
        assertEquals("1234567\n123456789.125\n10000000\n0.0000001\n-0\n",
            captured(() -> Writer.println(new double[] {1234567.0, 123456789.125, 1e7, 1e-7, -0.0})));
    }

    @Test
    void aDoublePastTwoToThe53IsPaddedWithZeros() {
        // The digits that tell the value from its neighbours, then zeros: what
        // Rust and Go write. C and C++ write the value's own digits there.
        assertEquals("100000000000000000000000 123456789012345680000" + NL,
            captured(() -> Writer.print(new double[] {1e23, 123456789012345680000.0})));
        assertEquals("17976931348623157" + "0".repeat(292) + NL, captured(() -> Writer.print(new double[] {Double.MAX_VALUE})));
        assertEquals("340282350000000000000000000000000000000" + NL, captured(() -> Writer.print(new float[] {Float.MAX_VALUE})));
    }

    @Test
    void aFloatIsWrittenAsAFloat() {
        assertEquals("0.1 16777216 0.000025 2 10000000" + NL, captured(() -> Writer.print(new float[] {0.1f, 16777216f, 2.5e-5f, 2f, 1e7f})));
        assertEquals("0.1\n16777216\n0.000025\n-0\n", captured(() -> Writer.println(new float[] {0.1f, 16777216f, 2.5e-5f, -0.0f})));
    }

    @Test
    void theSmallestSubnormalsTakeOneDigit() {
        // Double.toString never writes fewer than two: 4.9E-324, 9.9E-324.
        String zeros = "0." + "0".repeat(322);
        assertEquals(zeros + "05 " + zeros + "1 " + zeros + "15 " + zeros + "2" + NL, captured(() -> Writer.print(
            new double[] {Double.MIN_VALUE, 2 * Double.MIN_VALUE, 3 * Double.MIN_VALUE, 4 * Double.MIN_VALUE})));
        String narrow = "0." + "0".repeat(44);
        assertEquals(narrow + "1\n" + narrow + "3\n" + narrow + "4\n",
            captured(() -> Writer.println(new float[] {Float.MIN_VALUE, 2 * Float.MIN_VALUE, 3 * Float.MIN_VALUE})));
    }

    @Test
    void aBoxedDoubleOrFloatFollowsTheSameRule() {
        assertEquals("2 10000000 0.5 -0 NaN" + NL, captured(() -> Writer.print(List.of(2.0, 1e7, 0.5, -0.0, Double.NaN))));
        assertEquals("2|0.1" + NL, captured(() -> Writer.print(List.of(2f, 0.1f), "|")));
        assertEquals("2\n10000000\n0.5\n", captured(() -> Writer.println(List.of(2.0, 1e7, 0.5))));
        assertEquals("2\n0.1\n", captured(() -> Writer.println(List.of(2f, 0.1f))));
        // An element of another type is still its own toString.
        List<Number> mixed = List.of(1, 2.0, 3L, new java.math.BigDecimal("4.0"));
        assertEquals("1 2 3 4.0" + NL, captured(() -> Writer.print(mixed)));
        assertEquals("1\n2\n3\n4.0\n", captured(() -> Writer.println(mixed)));
    }

    @Test
    void everyDoubleAndFloatReadsBackWithNoExponent() {
        int n = 20_000;
        double[] doubles = new double[n];
        float[] floats = new float[n];
        java.util.Random random = new java.util.Random(20261205);
        for (int i = 0; i < n; i++) {
            // Every power of two first: there the gap below is half the gap above.
            do {
                doubles[i] = i < 2098 ? Math.scalb(1.0, i - 1074) : Double.longBitsToDouble(random.nextLong());
            } while (!Double.isFinite(doubles[i]));
            do {
                floats[i] = i < 277 ? Math.scalb(1.0f, i - 149) : Float.intBitsToFloat(random.nextInt());
            } while (!Float.isFinite(floats[i]));
        }
        String[] lines = captured(() -> Writer.println(doubles)).split("\n");
        assertEquals(n, lines.length);
        for (int i = 0; i < n; i++) {
            assertTrue(lines[i].matches("-?[0-9]+(\\.[0-9]+)?"), lines[i]);
            assertEquals(Double.doubleToLongBits(doubles[i]), Double.doubleToLongBits(Double.parseDouble(lines[i])), lines[i]);
        }
        lines = captured(() -> Writer.println(floats)).split("\n");
        assertEquals(n, lines.length);
        for (int i = 0; i < n; i++) {
            assertTrue(lines[i].matches("-?[0-9]+(\\.[0-9]+)?"), lines[i]);
            assertEquals(Float.floatToIntBits(floats[i]), Float.floatToIntBits(Float.parseFloat(lines[i])), lines[i]);
        }
    }
}
