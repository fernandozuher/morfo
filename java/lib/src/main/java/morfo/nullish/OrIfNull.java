package morfo.nullish;

/**
 * Null-coalescing utilities.
 * Returns the first non-null argument.
 */
public final class OrIfNull {

    private OrIfNull() {
    }

    /**
     * Returns the first non-null argument.
     *
     * <p>Pure null-coalescing: zero, empty strings, and false are all valid
     * values. A zero or empty string won't trigger the fallback.
     *
     * <pre>{@code
     * OrIfNull.orIfNull(null, 0, 10)       // returns 0
     * OrIfNull.orIfNull(null, "", "hi")    // returns ""
     * OrIfNull.orIfNull(null, null, 42)    // returns 42
     * }</pre>
     *
     * @param <T> the type of the values
     * @param values the values to check
     * @return the first non-null value, or null if every argument is
     *         null (including when there are none)
     */
    @SafeVarargs
    public static <T> T orIfNull(T... values) {
        for (T v : values) {
            if (v != null) {
                return v;
            }
        }
        // Every argument was null, so the last one is too — returning it
        // would throw on no arguments and say nothing extra otherwise.
        return null;
    }
}
