package morfo.collections;

/**
 * The 4 results of a {@link ReduceMany#of} call, positionally. Read them
 * with {@code r.a()} … {@code r.d()}. Record patterns also destructure it
 * — {@code if (r instanceof Reduced4(var a, var b, var c, var d)) ...} —
 * at the cost of a {@code switch} or an {@code if} to hold the pattern.
 *
 * @param <A> the first fold's accumulator type
 * @param <B> the second fold's accumulator type
 * @param <C> the third fold's accumulator type
 * @param <D> the fourth fold's accumulator type
 * @param a the first fold's result
 * @param b the second fold's result
 * @param c the third fold's result
 * @param d the fourth fold's result
 */
public record Reduced4<A, B, C, D>(A a, B b, C c, D d) {
}
