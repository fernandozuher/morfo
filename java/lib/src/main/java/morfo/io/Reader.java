package morfo.io;

import java.util.ArrayList;
import java.util.Collection;
import java.util.List;
import java.util.function.Function;
import java.util.function.Supplier;

/**
 * Static stdin-reading helpers.
 *
 * <p>The cast is passed explicitly as a {@code Function<String, T>} (e.g.
 * {@code Integer::parseInt}); Java has no {@code IParsable<T>}-style
 * interface to infer it from {@code T} alone.
 *
 * <p>See docs/modules/io-input.md.
 */
public final class Reader {
    private Reader() {
    }

    /**
     * The most elements {@link #read(int, Function)} reserves before it has
     * read one. A count comes from the input, so a huge one with nothing
     * behind it must end as an end-of-input error rather than an allocation
     * failure; the list simply grows past this when the tokens are there.
     */
    private static final int MAX_RESERVE = 1 << 16;

    /**
     * Reads a single whitespace-delimited token, cast with {@code parser}.
     * {@code parser} is always required — there is no default cast; for a
     * raw token, pass {@code Function.identity()} explicitly.
     *
     * @param <T> the parsed type
     * @param parser the cast applied to the token
     * @return the parsed token
     */
    public static <T> T read(Function<String, T> parser) {
        return parser.apply(Tokenizer.nextToken());
    }

    /**
     * Reads exactly {@code n} whitespace-delimited tokens, cast with
     * {@code parser}, into a List.
     *
     * @param <T> the parsed type
     * @param n how many tokens to read
     * @param parser the cast applied to each token
     * @return the parsed tokens, in order
     */
    public static <T> List<T> read(int n, Function<String, T> parser) {
        List<T> result = new ArrayList<>(Math.min(n, MAX_RESERVE));
        for (int i = 0; i < n; i++) {
            result.add(parser.apply(Tokenizer.nextToken()));
        }
        return result;
    }

    /**
     * Reads exactly {@code n} whitespace-delimited tokens, cast with
     * {@code parser}, into a collection produced by {@code collectionFactory}
     * (e.g. {@code HashSet::new}).
     *
     * @param <T> the parsed type
     * @param <C> the collection type produced
     * @param n how many tokens to read
     * @param parser the cast applied to each token
     * @param collectionFactory supplies the collection to fill
     * @return the collection, filled
     */
    public static <T, C extends Collection<T>> C read(
            int n, Function<String, T> parser, Supplier<C> collectionFactory) {
        C collection = collectionFactory.get();
        for (int i = 0; i < n; i++) {
            collection.add(parser.apply(Tokenizer.nextToken()));
        }
        return collection;
    }

    /**
     * Reads a full line, splits it on whitespace, casts each token with
     * {@code parser}, and collects the result into a collection produced by
     * {@code collectionFactory} (e.g. {@code ArrayList::new}, {@code HashSet::new}).
     *
     * <p>There is no bare {@code readLn(parser)} returning a {@code List} —
     * the target container is always spelled out at the call site.
     *
     * @param <T> the parsed type
     * @param <C> the collection type produced
     * @param parser the cast applied to each token
     * @param collectionFactory supplies the collection to fill
     * @return the collection, filled
     */
    public static <T, C extends Collection<T>> C readLn(
            Function<String, T> parser, Supplier<C> collectionFactory) {
        C collection = collectionFactory.get();
        Line line = new Line();
        for (int i = 0, count = line.count(); i < count; i++) {
            collection.add(parser.apply(line.next()));
        }
        return collection;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code boolean[]}.
     * <p>
     * One of eight per-primitive methods: generics cannot produce a
     * primitive array, only a boxed one.
     *
     * <p>Accepts only {@code "true"} and {@code "false"}, case-insensitively,
     * and throws {@link IllegalArgumentException} on anything else. Not
     * {@link Boolean#parseBoolean}, which never throws: under it {@code "yes"},
     * {@code "1"} and a mistyped {@code "ture"} are all
     * {@code false}, which is indistinguishable from a legitimate one — every
     * sibling method here rejects a token it cannot parse.
     *
     * @return the line's tokens as a {@code boolean} array
     */
    public static boolean[] readLnBooleans() {
        Line line = new Line();
        boolean[] result = new boolean[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = parseBoolean(line.next());
        }
        return result;
    }

    private static boolean parseBoolean(String token) {
        if (token.equalsIgnoreCase("true")) return true;
        if (token.equalsIgnoreCase("false")) return false;
        throw new IllegalArgumentException("morfo: cannot parse \"" + token + "\" as boolean");
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code byte[]}.
     *
     * @return the line's tokens as a {@code byte} array
     */
    public static byte[] readLnBytes() {
        Line line = new Line();
        byte[] result = new byte[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = NumberToken.toByte(line.next());
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code short[]}.
     *
     * @return the line's tokens as a {@code short} array
     */
    public static short[] readLnShorts() {
        Line line = new Line();
        short[] result = new short[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = NumberToken.toShort(line.next());
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code char[]},
     * one character per token.
     *
     * @return the line's tokens as a {@code char} array
     * @throws IllegalArgumentException if any token isn't exactly one
     *         character long: a longer token is a {@code String}
     *         ({@link #readLnStrings()}), not a {@code char}, and keeping
     *         only its first character would hide that
     */
    public static char[] readLnChars() {
        Line line = new Line();
        char[] result = new char[line.count()];
        for (int i = 0; i < result.length; i++) {
            String token = line.next();
            if (token.length() != 1) {
                throw new IllegalArgumentException(
                        "morfo: cannot parse \"" + token + "\" as char: not a single character");
            }
            result[i] = token.charAt(0);
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into an {@code int[]}.
     *
     * @return the line's tokens as a {@code int} array
     */
    public static int[] readLnInts() {
        Line line = new Line();
        int[] result = new int[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = NumberToken.toInt(line.next());
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code long[]}.
     *
     * @return the line's tokens as a {@code long} array
     */
    public static long[] readLnLongs() {
        Line line = new Line();
        long[] result = new long[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = NumberToken.toLong(line.next());
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code float[]}.
     *
     * @return the line's tokens as a {@code float} array
     */
    public static float[] readLnFloats() {
        Line line = new Line();
        float[] result = new float[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = NumberToken.toFloat(line.next());
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code double[]}.
     *
     * @return the line's tokens as a {@code double} array
     */
    public static double[] readLnDoubles() {
        Line line = new Line();
        double[] result = new double[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = NumberToken.toDouble(line.next());
        }
        return result;
    }

    /**
     * Reads a full line and splits it on whitespace into a {@code String[]}.
     *
     * @return the line's tokens as a {@code String} array
     */
    public static String[] readLnStrings() {
        Line line = new Line();
        String[] result = new String[line.count()];
        for (int i = 0; i < result.length; i++) {
            result[i] = line.next();
        }
        return result;
    }

    /**
     * Reads and discards a single whitespace-delimited token.
     */
    public static void skipInput() {
        Tokenizer.skipToken();
    }

    /**
     * Reads and discards exactly {@code n} whitespace-delimited tokens.
     *
     * @param n how many tokens to discard
     */
    public static void skipInput(int n) {
        for (int i = 0; i < n; i++) {
            Tokenizer.skipToken();
        }
    }

    /**
     * Reads and discards a full line.
     */
    public static void skipInputLn() {
        Tokenizer.nextLine();
    }

    /**
     * The next line's tokens, one at a time: the line as
     * {@link String#trim()} leaves it, cut at each run of the six characters
     * a regex's {@code \s} names. They are counted first and then cut, so an
     * array is made once at its size and no list of them is kept.
     */
    private static final class Line {
        private final String text = Tokenizer.nextLine().trim();
        private int start;

        /** How many tokens the line holds: one more than its runs of separators. */
        int count() {
            int count = 0;
            int at = 0;
            do {
                count++;
                at = afterSeparators(tokenEnd(at));
            } while (at < text.length());
            return count;
        }

        /** The next token. To be called as many times as {@link #count()} said. */
        String next() {
            int end = tokenEnd(start);
            String token = text.substring(start, end);
            start = afterSeparators(end);
            return token;
        }

        private int tokenEnd(int from) {
            int end = from;
            while (end < text.length() && !isSeparator(text.charAt(end))) {
                end++;
            }
            return end;
        }

        private int afterSeparators(int from) {
            int at = from;
            while (at < text.length() && isSeparator(text.charAt(at))) {
                at++;
            }
            return at;
        }

        private static boolean isSeparator(char c) {
            return c == ' ' || (c >= '\t' && c <= '\r');
        }
    }
}
