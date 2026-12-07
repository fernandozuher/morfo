package morfo.collections;

/**
 * The 6 results of a {@link ReduceMany#of} call, positionally. Read them
 * with {@code r.a()} … {@code r.f()}. Record patterns also destructure it
 * — {@code if (r instanceof Reduced6(var a, var b, var c, var d, var e,
 * var f)) ...} — at the cost of a {@code switch} or an {@code if} to hold
 * the pattern.
 *
 * @param <A> the first fold's accumulator type
 * @param <B> the second fold's accumulator type
 * @param <C> the third fold's accumulator type
 * @param <D> the fourth fold's accumulator type
 * @param <E> the fifth fold's accumulator type
 * @param <F> the sixth fold's accumulator type
 * @param a the first fold's result
 * @param b the second fold's result
 * @param c the third fold's result
 * @param d the fourth fold's result
 * @param e the fifth fold's result
 * @param f the sixth fold's result
 */
public record Reduced6<A, B, C, D, E, F>(A a, B b, C c, D d, E e, F f) {
}
