package morfo.collections;

import java.util.HashMap;
import java.util.Map;

/**
 * Frequency counting over an already-materialized collection. Reads no input —
 * compose it with {@code morfo.io.Reader}. See docs/modules/collections.md.
 */
public final class Counter {

    private Counter() {
    }

    /**
     * Returns a frequency map of the values in {@code values}:
     * {@code Counter.of(Reader.readLn(Integer::parseInt, ArrayList::new))}.
     *
     * @param <T> the element type
     * @param values the values to count
     * @return a map from each distinct value to its frequency
     */
    public static <T> Map<T, Integer> of(Iterable<T> values) {
        Map<T, Integer> counts = new HashMap<>();
        for (T v : values) {
            counts.merge(v, 1, Integer::sum);
        }
        return counts;
    }
}
