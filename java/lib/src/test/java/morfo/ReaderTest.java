package morfo;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.IOException;
import java.io.OutputStream;
import java.net.URISyntaxException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.TimeUnit;
import morfo.io.Reader;
import org.junit.jupiter.api.Test;

/**
 * Every reader through a real child JVM on a pipe: docs/modules/io-input.md. One child per group
 * of cases, since a JVM takes a moment to start.
 */
class ReaderTest {

    private static final String EOF = "!java.io.UncheckedIOException:java.io.EOFException";
    private static final String NFE = "!java.lang.NumberFormatException";
    private static final String IAE = "!java.lang.IllegalArgumentException";

    private static String location(Class<?> type) throws URISyntaxException {
        return Path.of(type.getProtectionDomain().getCodeSource().getLocation().toURI()).toString();
    }

    /** Runs ReaderChild with the given stdin, returning its output lines. */
    private static List<String> child(byte[] stdin, String heap, String... ops) throws Exception {
        List<String> command = new ArrayList<>(List.of(
                Path.of(System.getProperty("java.home"), "bin", "java").toString(),
                "-Xshare:auto", "-XX:TieredStopAtLevel=1", "-XX:+UseSerialGC", heap,
                "-cp", location(Reader.class) + java.io.File.pathSeparator + location(ReaderChild.class),
                ReaderChild.class.getName()));
        command.addAll(List.of(ops));
        Path errors = Files.createTempFile("morfo-child", ".err");
        try {
            Process process = new ProcessBuilder(command).redirectError(errors.toFile()).start();
            Thread writer = new Thread(() -> {
                try (OutputStream in = process.getOutputStream()) {
                    in.write(stdin);
                } catch (IOException ignored) {
                    // The child stopped reading; its output says what happened.
                }
            });
            writer.setDaemon(true);
            writer.start();
            byte[] out = process.getInputStream().readAllBytes();
            if (!process.waitFor(120, TimeUnit.SECONDS)) {
                process.destroyForcibly();
                throw new AssertionError("the child did not finish");
            }
            writer.join();
            assertEquals(0, process.exitValue(), "stderr: " + Files.readString(errors));
            return new String(out, StandardCharsets.UTF_8).lines().toList();
        } finally {
            Files.deleteIfExists(errors);
        }
    }

    private static List<String> child(String stdin, String... ops) throws Exception {
        return child(stdin.getBytes(StandardCharsets.UTF_8), "-Xmx256m", ops);
    }

    private static List<String> expect(String[] ops, String... answers) {
        List<String> out = new ArrayList<>();
        for (int i = 0; i < ops.length; i++) {
            out.add(ops[i] + "=" + answers[i]);
        }
        return out;
    }

    private static void check(String stdin, String[] ops, String... answers) throws Exception {
        assertEquals(expect(ops, answers), child(stdin, ops));
    }

    @Test
    void everyReaderOverOneCursor() throws Exception {
        String stdin = String.join("\n",
                "42",
                "-7000000000",
                "2.5",
                "héllo",
                "1 2 3",
                "5 5 4",
                "7 8",
                "true FALSE True",
                "-128 127",
                "-32768 32767",
                "a b é",
                "-2147483648 2147483647",
                "-9223372036854775808 9223372036854775807",
                "1.5 -2e3 NaN Infinity",
                "1.5 -2e3 NaN -Infinity 1e-320",
                "foo bar",
                "3 1 2",
                "3 1 2",
                "a b",
                "9 8 7",
                "drop tail",
                "a b c d",
                "whole line dropped",
                "next",
                "4 5 6",
                "");
        String[] ops = {
            "int", "long", "double", "str", "n:3", "nset:3", "nlist:2",
            "booleans", "bytes", "shorts", "chars", "ints", "longs", "floats", "doubles", "strings",
            "lnset", "ln", "lnstr", "calls",
            "skip", "strings", "skipn:2", "strings", "skipln", "str", "ints",
        };
        check(stdin, ops,
                "42", "-7000000000", "2.5", "h\\u00e9llo",
                "ArrayList[1, 2, 3]",
                "TreeSet[4, 5]",
                "LinkedList[7, 8]",
                "[true, false, true]",
                "[-128, 127]",
                "[-32768, 32767]",
                "[a, b, \\u00e9]",
                "[-2147483648, 2147483647]",
                "[-9223372036854775808, 9223372036854775807]",
                "[1.5, -2000.0, NaN, Infinity]",
                "[1.5, -2000.0, NaN, -Infinity, 1.0E-320]",
                "[foo, bar]",
                "TreeSet[1, 2, 3]",
                "ArrayList[3, 1, 2]",
                "ArrayDeque[a, b]",
                "1,[9, 8, 7],LinkedList[9, 8, 7]",
                "ok", "[tail]",
                "ok", "[c, d]",
                "ok", "next",
                "[4, 5, 6]");
    }

    @Test
    void anyReaderAtEndOfInputRaisesTheNamedError() throws Exception {
        String[] ops = {
            "int", "long", "double", "str", "n:1", "nset:1", "nlist:1",
            "booleans", "bytes", "shorts", "chars", "ints", "longs", "floats", "doubles", "strings",
            "ln", "lnset", "lnstr", "skip", "skipn:1", "skipln",
        };
        String[] all = new String[ops.length];
        Arrays.fill(all, EOF);
        check("", ops, all);
    }

    @Test
    void endOfInputAfterSomeTokens() throws Exception {
        check("1 2\n3\n", new String[] {"n:2", "nset:2"}, "ArrayList[1, 2]", EOF);
        check("1\n", new String[] {"nlist:2"}, EOF);
        check("1\n", new String[] {"skipn:2"}, EOF);
    }

    @Test
    void aCountOfZeroReadsNothing() throws Exception {
        check("", new String[] {"n:0", "nset:0", "nlist:0", "skipn:0"},
                "ArrayList[]", "TreeSet[]", "LinkedList[]", "ok");
    }

    @Test
    void anUnparseableTokenRaisesTheNamedError() throws Exception {
        String stdin = String.join("\n",
                "x", "1.5", "y",
                "1 x", "1 2.5",
                "128", "-129", "32768", "-32769", "2147483648", "9223372036854775808",
                "z", "z",
                "yes", "1", "ture",
                "ab", "😀",
                "1 x",
                "");
        String[] ops = {
            "int", "long", "double",
            "ints", "longs",
            "bytes", "bytes", "shorts", "shorts", "ints", "longs",
            "floats", "doubles",
            "booleans", "booleans", "booleans",
            "chars", "chars",
            "ln",
        };
        check(stdin, ops,
                NFE, NFE, NFE,
                NFE, NFE,
                NFE, NFE, NFE, NFE, NFE, NFE,
                NFE, NFE,
                IAE, IAE, IAE,
                IAE, IAE,
                NFE);
    }

    @Test
    void aBadTokenInAReadOfNIsTheParsersError() throws Exception {
        check("1 x\n", new String[] {"n:2"}, NFE);
        check("1 x\n", new String[] {"nset:2"}, NFE);
    }

    @Test
    void valuesThatFillEachTypeAreAccepted() throws Exception {
        check("3.4028235E38 1.4E-45\n1.7976931348623157E308 4.9E-324\n",
                new String[] {"floats", "doubles"},
                "[3.4028235E38, 1.4E-45]",
                "[1.7976931348623157E308, 4.9E-324]");
    }

    @Test
    void booleanTokensAreCaseInsensitive() throws Exception {
        check("TrUe fAlSe\n", new String[] {"booleans"}, "[true, false]");
    }

    @Test
    void asciiWhitespaceDelimitsInBothReaders() throws Exception {
        check("1\t2\f3\u000b4 5\r\n", new String[] {"ints"}, "[1, 2, 3, 4, 5]");
        check("1\t2\f3\u000b4 5\r\n", new String[] {"int", "int", "int", "int", "int"}, "1", "2", "3", "4", "5");
        check("  \t 1 2 \t\n", new String[] {"strings"}, "[1, 2]");
    }

    @Test
    void lineReadersSkipBlankLinesAndLeadingWhitespace() throws Exception {
        check("\n\n1 2\n", new String[] {"ints"}, "[1, 2]");
        check("\r\n1 2\r\n", new String[] {"ints"}, "[1, 2]");
    }

    @Test
    void readThenLineComposes() throws Exception {
        check("1 2\n3 4\n", new String[] {"int", "ints", "ints"}, "1", "[2]", "[3, 4]");
        check("5\n6 7\n", new String[] {"int", "strings"}, "5", "[6, 7]");
    }

    @Test
    void aReaderCapturesStdinSoSetInIsNoSeam() throws Exception {
        // Once captured, the swap appears to work and the first stream keeps draining.
        check("1 2\n", new String[] {"int", "setin:999", "int"}, "1", "ok", "2");
        // The capture happens on first use, so a swap before it is the one captured,
        // and no later swap replaces it.
        check("1\n", new String[] {"setin:77", "int", "setin:88", "int"}, "ok", "77", "ok", EOF);
    }

    @Test
    void aVeryLongTokenAndAVeryLongLine() throws Exception {
        byte[] token = "x".repeat(8_000_000).getBytes(StandardCharsets.US_ASCII);
        byte[] line = ("7 ".repeat(300_000) + "\n").getBytes(StandardCharsets.US_ASCII);
        byte[] stdin = new byte[token.length + 1 + line.length];
        System.arraycopy(token, 0, stdin, 0, token.length);
        stdin[token.length] = '\n';
        System.arraycopy(line, 0, stdin, token.length + 1, line.length);
        assertEquals(List.of("strlen=8000000", "intsum=300000,2100000"),
                child(stdin, "-Xmx512m", "strlen", "intsum"));
    }

    private static long bytes(String line) {
        return Long.parseLong(line.substring(line.indexOf('=') + 1));
    }

    @Test
    void aTokenCostsOneStringAndASkippedTokenNone() throws Exception {
        // The first operation of each kind pays for what the JVM loads to run it.
        String stdin = "12345 ".repeat(100) + "\n" + "12345 67\n".repeat(4000);
        List<String> out = child(stdin, "skipn:50", "str", "bytes.skipn:8",
                "bytes.skipn:6000", "bytes.str:8", "bytes.str:1000", "int");
        assertEquals("int=67", out.get(6));
        // Under a byte a token: what the measuring itself allocates, and no more.
        long skipped = bytes(out.get(3));
        assertTrue(skipped < 6000, "6000 skipped tokens allocated " + skipped + " bytes");
        // A String and its array, for a token of up to eight bytes: 48 bytes. A token built in a
        // StringBuilder of its own is at least twice that.
        long read = bytes(out.get(5));
        assertTrue(read <= 64 * 1000, "1000 tokens read allocated " + read + " bytes");
    }

    @Test
    void aNegativeCountReadsNoToken() throws Exception {
        // Whether a negative count is an error is the author's question; that it consumes nothing is not.
        List<String> out = child("5\n", "n:-1", "nset:-1", "nlist:-1", "skipn:-1", "int");
        assertEquals(5, out.size());
        assertEquals("int=5", out.get(4));
        assertNotEquals("n:-1=!java.lang.OutOfMemoryError", out.get(0));
    }

    @Test
    void anEnormousCountIntoAListRaisesEndOfInput() throws Exception {
        check("1\n", new String[] {"n:" + Integer.MAX_VALUE}, EOF);
    }

    @Test
    void lineReadersSkipLinesHoldingOnlyWhitespace() throws Exception {
        check("   \n \t \n1 2\n", new String[] {"ints"}, "[1, 2]");
        check("   \n1 2\n3\n", new String[] {"skipln", "int"}, "ok", "3");
        check("   \n", new String[] {"ints"}, EOF);
        check("   \n", new String[] {"skipln"}, EOF);
        check("\t\n3\n", new String[] {"strings"}, "[3]");
    }

    @Test
    void anEnormousCountIsConsumedLazilyWithAFactory() throws Exception {
        check("1\n", new String[] {"nset:" + Integer.MAX_VALUE}, EOF);
        check("1\n", new String[] {"nlist:" + Integer.MAX_VALUE}, EOF);
        check("1\n", new String[] {"skipn:" + Integer.MAX_VALUE}, EOF);
    }

    // The grammar of a numeric token (docs/modules/io-input.md) in the readers that name their
    // type. read(parser) and readLn(parser, factory) take what the caller's parser takes.

    /** One line of stdin and one op per token, each expected to be refused. */
    private static void refused(String op, String... tokens) throws Exception {
        String[] ops = new String[tokens.length];
        String[] answers = new String[tokens.length];
        Arrays.fill(ops, op);
        Arrays.fill(answers, NFE);
        check(String.join("\n", tokens) + "\n", ops, answers);
    }

    @Test
    void anIntegerTokenIsASignAndAsciiDecimalDigits() throws Exception {
        check("+5 -0 010 08 -7\n+5 -0 010 08 -7\n+5 -0 010 08 -7\n+5 -0 010 08 -7\n",
                new String[] {"ints", "longs", "shorts", "bytes"},
                "[5, 0, 10, 8, -7]", "[5, 0, 10, 8, -7]", "[5, 0, 10, 8, -7]", "[5, 0, 10, 8, -7]");
        // Arabic-Indic, fullwidth and Devanagari digits: Character.digit reads them.
        String[] notAscii = {"\u0663", "\uff11\uff12", "1\u0969", "-\u0665"};
        String[] notDecimal = {"0x10", "0b11", "0o17", "1_000", "1e3", "5.0", "12abc", "+", "-", "++5", "5-"};
        for (String op : new String[] {"ints", "longs", "shorts", "bytes"}) {
            refused(op, notAscii);
            refused(op, notDecimal);
        }
    }

    @Test
    void aFloatingPointTokenIsDecimal() throws Exception {
        String accepted = "1.5 -2 +3 .5 5. 1e3 1E-2 +1.5e+2 010 -0\n";
        check(accepted + accepted, new String[] {"doubles", "floats"},
                "[1.5, -2.0, 3.0, 0.5, 5.0, 1000.0, 0.01, 150.0, 10.0, -0.0]",
                "[1.5, -2.0, 3.0, 0.5, 5.0, 1000.0, 0.01, 150.0, 10.0, -0.0]");
        // What Double.parseDouble takes beyond a decimal number: a type suffix, a hexadecimal
        // significand, and any character up to a space around the digits.
        String[] notDecimal = {
            "1d", "1D", "1.5f", "1F", "0x1p3", "0x10", "1p3", "7 \u00011.5 7", "7 1.5\u0001 7",
            "1e", "1e+", ".", "e5", "+", "1_0", "1,5", "++1", "1.5.2", "\u0663.5",
        };
        refused("doubles", notDecimal);
        refused("floats", notDecimal);
    }

    @Test
    void infInfinityAndNanInAnyCaseWithASign() throws Exception {
        String words = "inf -inf +INF Infinity -iNfInItY +infinity nan NaN -nan +NAN\n";
        String answer = "[Infinity, -Infinity, Infinity, Infinity, -Infinity, Infinity, NaN, NaN, NaN, NaN]";
        check(words + words, new String[] {"doubles", "floats"}, answer, answer);
        String[] notWords = {"infinit", "in", "nan(abc)", "nan()", "nanx", "infinityy", "i", "-", "+-inf"};
        refused("doubles", notWords);
        refused("floats", notWords);
    }

    @Test
    void aNumberPastTheLargestIsRefusedAndOneUnderTheSmallestRounds() throws Exception {
        refused("doubles", "1e400", "-1e400", "1.7976931348623159e308");
        refused("floats", "1e39", "-1e39", "3.4028236e38", "1e400");
        check("1e-400 -1e-400 5e-324 2.2250738585072011e-308 1.7976931348623157e308\n"
                + "1e-50 -1e-50 1e-45 1e-39 3.4028235e38\n",
                new String[] {"doubles", "floats"},
                "[0.0, -0.0, 4.9E-324, 2.225073858507201E-308, 1.7976931348623157E308]",
                "[0.0, -0.0, 1.4E-45, 1.0E-39, 3.4028235E38]");
    }
}
