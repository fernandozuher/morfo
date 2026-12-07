package morfo.io;

/**
 * The grammar of a numeric token, for the readers that name their type
 * ({@code readLnInts} and its family). See docs/modules/io-input.md.
 *
 * <p>The parsers of {@code java.lang} take more than that grammar:
 * {@code Integer.parseInt} reads a digit of any script, and
 * {@code Double.parseDouble} a type suffix ({@code 1d}, {@code 1.5f}), a
 * hexadecimal significand ({@code 0x1p3}) and any character up to a space
 * around the digits, while it spells its words {@code Infinity} and
 * {@code NaN} in that case alone and answers infinity for a number past the
 * largest. Each token is checked here first, then handed to them.
 */
final class NumberToken {
    private NumberToken() {
    }

    static byte toByte(String token) {
        return Byte.parseByte(integer(token, "byte"));
    }

    static short toShort(String token) {
        return Short.parseShort(integer(token, "short"));
    }

    static int toInt(String token) {
        return Integer.parseInt(integer(token, "int"));
    }

    static long toLong(String token) {
        return Long.parseLong(integer(token, "long"));
    }

    static float toFloat(String token) {
        int word = word(token);
        if (word != 0) {
            return word == NAN ? Float.NaN : word * Float.POSITIVE_INFINITY;
        }
        float value = Float.parseFloat(decimal(token, "float"));
        if (Float.isInfinite(value)) {
            throw outOfRange(token, "float");
        }
        return value;
    }

    static double toDouble(String token) {
        int word = word(token);
        if (word != 0) {
            return word == NAN ? Double.NaN : word * Double.POSITIVE_INFINITY;
        }
        double value = Double.parseDouble(decimal(token, "double"));
        if (Double.isInfinite(value)) {
            throw outOfRange(token, "double");
        }
        return value;
    }

    /** {@code [+-]?[0-9]+}, the digits ASCII; the range is the parser's to check. */
    private static String integer(String token, String type) {
        int first = afterSign(token);
        if (first == token.length() || digits(token, first) != token.length()) {
            throw cannotParse(token, type);
        }
        return token;
    }

    /** {@code [+-]? ( digits [ . [digits] ] | . digits ) ( [eE] [+-]? digits )?}. */
    private static String decimal(String token, String type) {
        int first = afterSign(token);
        int at = digits(token, first);
        int significand = at - first;
        if (at < token.length() && token.charAt(at) == '.') {
            int fraction = digits(token, at + 1);
            significand += fraction - (at + 1);
            at = fraction;
        }
        if (significand == 0) {
            throw cannotParse(token, type);
        }
        if (at < token.length() && (token.charAt(at) == 'e' || token.charAt(at) == 'E')) {
            int exponent = afterSign(token, at + 1);
            at = digits(token, exponent);
            if (at == exponent) {
                throw cannotParse(token, type);
            }
        }
        if (at != token.length()) {
            throw cannotParse(token, type);
        }
        return token;
    }

    private static final int NAN = 2;

    /**
     * {@code inf} or {@code infinity} in any case, with an optional sign: 1 or
     * -1. {@code nan} likewise: {@link #NAN}. Anything else: 0.
     */
    private static int word(String token) {
        int first = afterSign(token);
        int length = token.length() - first;
        if (length == 3 && token.regionMatches(true, first, "nan", 0, 3)) {
            return NAN;
        }
        if ((length == 3 || length == 8) && token.regionMatches(true, first, "infinity", 0, length)) {
            return token.charAt(0) == '-' ? -1 : 1;
        }
        return 0;
    }

    private static int afterSign(String token) {
        return afterSign(token, 0);
    }

    private static int afterSign(String token, int from) {
        boolean signed = from < token.length() && (token.charAt(from) == '+' || token.charAt(from) == '-');
        return signed ? from + 1 : from;
    }

    /** The index after the run of ASCII digits that starts at {@code from}. */
    private static int digits(String token, int from) {
        int at = from;
        while (at < token.length() && token.charAt(at) >= '0' && token.charAt(at) <= '9') {
            at++;
        }
        return at;
    }

    private static NumberFormatException cannotParse(String token, String type) {
        return new NumberFormatException("morfo: cannot parse \"" + token + "\" as " + type);
    }

    private static NumberFormatException outOfRange(String token, String type) {
        return new NumberFormatException("morfo: \"" + token + "\" is out of range for " + type);
    }
}
