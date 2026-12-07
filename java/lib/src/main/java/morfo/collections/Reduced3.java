package morfo.collections;

/**
 * The 3 results of a {@link ReduceMany#of} call, positionally. Read them
 * with {@code r.a()}, {@code r.b()}, {@code r.c()}. Record patterns also
 * destructure it — {@code if (r instanceof Reduced3(var a, var b, var c))
 * ...} — at the cost of a {@code switch} or an {@code if} to hold the
 * pattern.
 *
 * @param <A> the first fold's accumulator type
 * @param <B> the second fold's accumulator type
 * @param <C> the third fold's accumulator type
 * @param a the first fold's result
 * @param b the second fold's result
 * @param c the third fold's result
 */
public record Reduced3<A, B, C>(A a, B b, C c) {
}
