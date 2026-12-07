package morfo.sets;

import java.util.HashSet;
import java.util.Set;

/**
 * Relations between two sets that {@code java.util.Set} does not spell. Reads
 * no input — compose it with {@code morfo.io.Reader}. See
 * docs/modules/sets.md.
 *
 * <p>One function, deliberately. The other three relations the module defines
 * have a route in the JDK already — {@code other.containsAll(s)} for subset,
 * {@code s.containsAll(other)} for superset, {@code Collections.disjoint} for
 * disjointness — and the inclusion rule asks for no route or a trap, not a
 * better-reading one. Symmetric difference has no route in any form: the
 * idiom is a mutable copy and a {@code remove}-or-{@code add} loop, four lines
 * that read as a puzzle.
 *
 * <p>{@code Sets} is a holder of its own rather than a method on {@code
 * morfo.collections.Elements}, since these take two collections and answer
 * with a relation, not with an element.
 */
public final class Sets {

    private Sets() {
    }

    /**
     * Returns a new set of the elements in exactly one of {@code s} and
     * {@code other}: {@code Sets.symmetricDifference(seen, wanted)}.
     *
     * <p>Neither input is modified — that is the distinction from the
     * mutate-the-receiver spelling other platforms ship. An empty input gives
     * the other set, copied. The result is a {@code HashSet}, so its iteration
     * order is its own and not either input's. O(|s| + |other|) lookups and
     * one allocation.
     *
     * @param <T> the element type
     * @param s one set, never modified
     * @param other the other set, never modified
     * @return a new set holding the elements of exactly one of them
     */
    public static <T> Set<T> symmetricDifference(Set<? extends T> s, Set<? extends T> other) {
        Set<T> result = new HashSet<>(s);
        for (T v : other) {
            if (!result.remove(v)) {
                result.add(v);
            }
        }
        return result;
    }
}
