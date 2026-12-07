package morfo.collections;

/**
 * The 2 results of a {@link ReduceMany#of} call, positionally. Read them
 * with {@code r.a()}, {@code r.b()}. Record patterns also destructure it
 * — {@code if (r instanceof Reduced2(var a, var b)) ...} — at the cost of
 * a {@code switch} or an {@code if} to hold the pattern.
 *
 * @param <A> the first fold's accumulator type
 * @param <B> the second fold's accumulator type
 * @param a the first fold's result
 * @param b the second fold's result
 */
public record Reduced2<A, B>(A a, B b) {
}
