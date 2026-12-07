package morfo.collections;

import java.util.Iterator;
import java.util.function.BiFunction;
import java.util.stream.Stream;

/**
 * Runs N folds over one stream in a single pass, each keeping its own
 * accumulator type. Folds are given as alternating operation and seed
 * arguments. One overload and one result record per arity, 2 through 8.
 *
 * <p>Prefer {@code Collectors.teeing} when two folds are enough — it is the JDK's
 * own two-way version of this. See docs/modules/collections.md.
 */
public final class ReduceMany {

    private ReduceMany() {
    }

    /**
     * Runs every fold over {@code values} in one pass, returning their results
     * positionally. Consumes the stream once; empty input returns the seeds.
     *
     * <pre>{@code
     * var r = ReduceMany.of(list.stream(),
     *         Integer::sum, 0,
     *         Math::max, Integer.MIN_VALUE);
     * }</pre>
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @return the 2 results, positionally
     */
    public static <T, A, B> Reduced2<A, B> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB) {
        A a = seedA;
        B b = seedB;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
        }

        return new Reduced2<>(a, b);
    }

    /**
     * {@code ReduceMany.of} with 3 folds.
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param <C> the third fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @param opC the third fold's operation
     * @param seedC the third fold's initial accumulator
     * @return the 3 results, positionally
     */
    public static <T, A, B, C> Reduced3<A, B, C> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB,
            BiFunction<C, T, C> opC, C seedC) {
        A a = seedA;
        B b = seedB;
        C c = seedC;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
            c = opC.apply(c, value);
        }

        return new Reduced3<>(a, b, c);
    }

    /**
     * {@code ReduceMany.of} with 4 folds.
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param <C> the third fold's accumulator type
     * @param <D> the fourth fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @param opC the third fold's operation
     * @param seedC the third fold's initial accumulator
     * @param opD the fourth fold's operation
     * @param seedD the fourth fold's initial accumulator
     * @return the 4 results, positionally
     */
    public static <T, A, B, C, D> Reduced4<A, B, C, D> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB,
            BiFunction<C, T, C> opC, C seedC,
            BiFunction<D, T, D> opD, D seedD) {
        A a = seedA;
        B b = seedB;
        C c = seedC;
        D d = seedD;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
            c = opC.apply(c, value);
            d = opD.apply(d, value);
        }

        return new Reduced4<>(a, b, c, d);
    }

    /**
     * {@code ReduceMany.of} with 5 folds.
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param <C> the third fold's accumulator type
     * @param <D> the fourth fold's accumulator type
     * @param <E> the fifth fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @param opC the third fold's operation
     * @param seedC the third fold's initial accumulator
     * @param opD the fourth fold's operation
     * @param seedD the fourth fold's initial accumulator
     * @param opE the fifth fold's operation
     * @param seedE the fifth fold's initial accumulator
     * @return the 5 results, positionally
     */
    public static <T, A, B, C, D, E> Reduced5<A, B, C, D, E> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB,
            BiFunction<C, T, C> opC, C seedC,
            BiFunction<D, T, D> opD, D seedD,
            BiFunction<E, T, E> opE, E seedE) {
        A a = seedA;
        B b = seedB;
        C c = seedC;
        D d = seedD;
        E e = seedE;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
            c = opC.apply(c, value);
            d = opD.apply(d, value);
            e = opE.apply(e, value);
        }

        return new Reduced5<>(a, b, c, d, e);
    }

    /**
     * {@code ReduceMany.of} with 6 folds.
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param <C> the third fold's accumulator type
     * @param <D> the fourth fold's accumulator type
     * @param <E> the fifth fold's accumulator type
     * @param <F> the sixth fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @param opC the third fold's operation
     * @param seedC the third fold's initial accumulator
     * @param opD the fourth fold's operation
     * @param seedD the fourth fold's initial accumulator
     * @param opE the fifth fold's operation
     * @param seedE the fifth fold's initial accumulator
     * @param opF the sixth fold's operation
     * @param seedF the sixth fold's initial accumulator
     * @return the 6 results, positionally
     */
    public static <T, A, B, C, D, E, F> Reduced6<A, B, C, D, E, F> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB,
            BiFunction<C, T, C> opC, C seedC,
            BiFunction<D, T, D> opD, D seedD,
            BiFunction<E, T, E> opE, E seedE,
            BiFunction<F, T, F> opF, F seedF) {
        A a = seedA;
        B b = seedB;
        C c = seedC;
        D d = seedD;
        E e = seedE;
        F f = seedF;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
            c = opC.apply(c, value);
            d = opD.apply(d, value);
            e = opE.apply(e, value);
            f = opF.apply(f, value);
        }

        return new Reduced6<>(a, b, c, d, e, f);
    }

    /**
     * {@code ReduceMany.of} with 7 folds.
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param <C> the third fold's accumulator type
     * @param <D> the fourth fold's accumulator type
     * @param <E> the fifth fold's accumulator type
     * @param <F> the sixth fold's accumulator type
     * @param <G> the seventh fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @param opC the third fold's operation
     * @param seedC the third fold's initial accumulator
     * @param opD the fourth fold's operation
     * @param seedD the fourth fold's initial accumulator
     * @param opE the fifth fold's operation
     * @param seedE the fifth fold's initial accumulator
     * @param opF the sixth fold's operation
     * @param seedF the sixth fold's initial accumulator
     * @param opG the seventh fold's operation
     * @param seedG the seventh fold's initial accumulator
     * @return the 7 results, positionally
     */
    public static <T, A, B, C, D, E, F, G> Reduced7<A, B, C, D, E, F, G> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB,
            BiFunction<C, T, C> opC, C seedC,
            BiFunction<D, T, D> opD, D seedD,
            BiFunction<E, T, E> opE, E seedE,
            BiFunction<F, T, F> opF, F seedF,
            BiFunction<G, T, G> opG, G seedG) {
        A a = seedA;
        B b = seedB;
        C c = seedC;
        D d = seedD;
        E e = seedE;
        F f = seedF;
        G g = seedG;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
            c = opC.apply(c, value);
            d = opD.apply(d, value);
            e = opE.apply(e, value);
            f = opF.apply(f, value);
            g = opG.apply(g, value);
        }

        return new Reduced7<>(a, b, c, d, e, f, g);
    }

    /**
     * {@code ReduceMany.of} with 8 folds.
     *
     * @param <T> the element type of {@code values}
     * @param <A> the first fold's accumulator type
     * @param <B> the second fold's accumulator type
     * @param <C> the third fold's accumulator type
     * @param <D> the fourth fold's accumulator type
     * @param <E> the fifth fold's accumulator type
     * @param <F> the sixth fold's accumulator type
     * @param <G> the seventh fold's accumulator type
     * @param <H> the eighth fold's accumulator type
     * @param values the sequence to fold, consumed once
     * @param opA the first fold's operation
     * @param seedA the first fold's initial accumulator
     * @param opB the second fold's operation
     * @param seedB the second fold's initial accumulator
     * @param opC the third fold's operation
     * @param seedC the third fold's initial accumulator
     * @param opD the fourth fold's operation
     * @param seedD the fourth fold's initial accumulator
     * @param opE the fifth fold's operation
     * @param seedE the fifth fold's initial accumulator
     * @param opF the sixth fold's operation
     * @param seedF the sixth fold's initial accumulator
     * @param opG the seventh fold's operation
     * @param seedG the seventh fold's initial accumulator
     * @param opH the eighth fold's operation
     * @param seedH the eighth fold's initial accumulator
     * @return the 8 results, positionally
     */
    public static <T, A, B, C, D, E, F, G, H> Reduced8<A, B, C, D, E, F, G, H> of(
            Stream<T> values,
            BiFunction<A, T, A> opA, A seedA,
            BiFunction<B, T, B> opB, B seedB,
            BiFunction<C, T, C> opC, C seedC,
            BiFunction<D, T, D> opD, D seedD,
            BiFunction<E, T, E> opE, E seedE,
            BiFunction<F, T, F> opF, F seedF,
            BiFunction<G, T, G> opG, G seedG,
            BiFunction<H, T, H> opH, H seedH) {
        A a = seedA;
        B b = seedB;
        C c = seedC;
        D d = seedD;
        E e = seedE;
        F f = seedF;
        G g = seedG;
        H h = seedH;

        for (Iterator<T> it = values.iterator(); it.hasNext(); ) {
            T value = it.next();
            a = opA.apply(a, value);
            b = opB.apply(b, value);
            c = opC.apply(c, value);
            d = opD.apply(d, value);
            e = opE.apply(e, value);
            f = opF.apply(f, value);
            g = opG.apply(g, value);
            h = opH.apply(h, value);
        }

        return new Reduced8<>(a, b, c, d, e, f, g, h);
    }
}
