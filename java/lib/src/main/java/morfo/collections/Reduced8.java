package morfo.collections;

/**
 * The 8 results of a {@link ReduceMany#of} call, positionally. Read them
 * with {@code r.a()} … {@code r.h()}. Record patterns also destructure it
 * — {@code if (r instanceof Reduced8(var a, var b, var c, var d, var e,
 * var f, var g, var h)) ...} — at the cost of a {@code switch} or an
 * {@code if} to hold the pattern.
 *
 * @param <A> the first fold's accumulator type
 * @param <B> the second fold's accumulator type
 * @param <C> the third fold's accumulator type
 * @param <D> the fourth fold's accumulator type
 * @param <E> the fifth fold's accumulator type
 * @param <F> the sixth fold's accumulator type
 * @param <G> the seventh fold's accumulator type
 * @param <H> the eighth fold's accumulator type
 * @param a the first fold's result
 * @param b the second fold's result
 * @param c the third fold's result
 * @param d the fourth fold's result
 * @param e the fifth fold's result
 * @param f the sixth fold's result
 * @param g the seventh fold's result
 * @param h the eighth fold's result
 */
public record Reduced8<A, B, C, D, E, F, G, H>(A a, B b, C c, D d, E e, F f, G g, H h) {
}
