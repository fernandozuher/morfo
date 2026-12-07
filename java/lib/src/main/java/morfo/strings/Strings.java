package morfo.strings;

/**
 * The handful of string operations Java's immutable {@code String} makes the
 * caller pay a round trip for. Reads no input — compose it with {@code
 * morfo.io.Reader}. See docs/modules/strings.md.
 *
 * <p>Deliberately small: formatting, splitting, trimming, casing and searching
 * all ship with the JDK, and {@code reverse} is one {@code StringBuilder} call
 * away, so it is omitted. What is left is counting a literal, which Java
 * spells with a regex, and replacing one position, which Java spells with a
 * second whole object.
 */
public final class Strings {

    private Strings() {
    }

    /**
     * Returns how many <strong>non-overlapping</strong> occurrences of
     * {@code sub} appear in {@code s}, scanning left to right:
     * {@code Strings.countSubstring(line, "ab")}.
     *
     * <p>{@code countSubstring("aaa", "aa")} is 1, not 2 — the scan resumes
     * past each match, which is the answer Python's {@code str.count} and Go's
     * {@code strings.Count} give. An empty {@code sub} counts
     * <strong>0</strong>, not {@code s.length() + 1}: the empty string occurs
     * everywhere, which is a count nobody wants, and this deliberately
     * diverges from those two hosts there. A {@code sub} longer than {@code s}
     * counts 0.
     *
     * <p>The unit is the {@code char} — UTF-16 code units, never graphemes —
     * as everywhere else in {@code String}.
     *
     * <p>The JDK route is
     * {@code Pattern.compile(Pattern.quote(sub)).matcher(s).results().count()}:
     * a compiled pattern, an escape and a stream, to count a literal. This is
     * a plain {@code indexOf} scan, O(n·m) worst case and O(1) space.
     *
     * @param s the text to scan
     * @param sub the literal to look for
     * @return how many non-overlapping occurrences there are
     */
    public static int countSubstring(String s, String sub) {
        if (sub.isEmpty()) {
            return 0;
        }
        int count = 0;
        for (int i = s.indexOf(sub); i >= 0; i = s.indexOf(sub, i + sub.length())) {
            count++;
        }
        return count;
    }

    /**
     * Returns {@code s} with the character at {@code index} replaced, as a
     * <strong>new string</strong>: {@code Strings.withCharAt(word, 0, 'M')}.
     *
     * <p>The original is never modified — the name says so. {@code index} is a
     * {@code char} index, the host's own string unit, and a negative one is an
     * error rather than a position counted from the end: that convention lives
     * in {@code morfo.collections.Elements.at}, and a string index that
     * silently wraps is a bug factory. An index outside the string throws, the
     * way {@code String.charAt} does. The replacement is exactly one
     * character, which the {@code char} parameter enforces.
     *
     * <p>The JDK route is a whole second object —
     * {@code var b = new StringBuilder(s); b.setCharAt(i, c); b.toString()} —
     * to change one {@code char}. O(n) and one allocation.
     *
     * @param s the text to copy from
     * @param index the position to replace, in {@code [0, s.length())}
     * @param c the character to put there
     * @return a new string differing from {@code s} at that position only
     * @throws StringIndexOutOfBoundsException if {@code index} is negative or
     *     not less than the length
     */
    public static String withCharAt(String s, int index, char c) {
        if (index < 0 || index >= s.length()) {
            throw new StringIndexOutOfBoundsException(
                    "index " + index + ", length " + s.length());
        }
        char[] characters = s.toCharArray();
        characters[index] = c;
        return new String(characters);
    }
}
