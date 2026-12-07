package morfo.nullish;

import java.lang.reflect.Array;
import java.math.BigDecimal;
import java.math.BigInteger;
import java.util.Collection;
import java.util.Map;

/**
 * Falsy-aware coalescing utilities.
 * Returns the first truthy argument, where falsy is defined by morfo's
 * consistent set.
 */
public final class OrIfFalsy {

    private OrIfFalsy() {
    }

    /**
     * Determines if a value is falsy by morfo's definition.
     * Falsy: false, 0, empty string, empty collections, and null.
     */
    private static boolean isFalsy(Object v) {
        return switch (v) {
            case null -> true;
            case Boolean b -> !b;
            // A char is an integral type of the language, and NUL is its
            // zero, though Character is not a Number.
            case Character c -> c == '\0';
            // BigInteger and BigDecimal ahead of the general Number case:
            // doubleValue() would round, so a value above 2^53 could compare
            // equal to zero, and BigDecimal("0.00") needs signum, not equals.
            case BigInteger n -> n.signum() == 0;
            case BigDecimal n -> n.signum() == 0;
            case Number n -> n.doubleValue() == 0;
            case String s -> s.isEmpty();
            case Collection<?> c -> c.isEmpty();
            // Map is not a Collection, so without this an empty HashMap is
            // truthy in Java and falsy in the dynamic ports.
            case Map<?, ?> m -> m.isEmpty();
            // Array.getLength, not a cast to Object[]: a primitive array such
            // as int[] is an Object but not an Object[], so the cast would
            // miss it and call an empty int[] truthy.
            default -> v.getClass().isArray() && Array.getLength(v) == 0;
        };
    }

    /**
     * Returns the first truthy argument, where falsy is: false, 0, empty string,
     * empty collections, and null.
     *
     * <pre>{@code
     * OrIfFalsy.orIfFalsy(0, 10)              // returns 10
     * OrIfFalsy.orIfFalsy("", "default")      // returns "default"
     * OrIfFalsy.orIfFalsy(false, true)        // returns true
     * }</pre>
     *
     * @param <T> the type of the values
     * @param values the values to check
     * @return the first truthy value; the last argument if every one is
     *         falsy; or null if there are no arguments at all
     */
    @SafeVarargs
    public static <T> T orIfFalsy(T... values) {
        for (T v : values) {
            if (!isFalsy(v)) {
                return v;
            }
        }
        // The last argument, not null: two falsy values need not be equal —
        // distinct empty collections are all falsy — so the caller's own
        // last value is the meaningful answer. Guarded because with no
        // arguments there is no last one.
        return values.length > 0 ? values[values.length - 1] : null;
    }
}
