namespace Morfo.Collections;

/// <summary>
/// Runs N folds over one sequence in a single pass, each keeping its own
/// accumulator type. Folds are given as alternating operation and seed
/// arguments. One overload per arity, 2 through 8.
/// </summary>
public static class AggregateManyExtensions
{
    /// <summary>
    /// Runs every fold over <paramref name="values"/> in one pass, returning
    /// their results positionally. Enumerates <paramref name="values"/> once;
    /// empty input returns the seeds. See docs/modules/collections.md.
    /// </summary>
    /// <example><code>
    /// var (sum, biggest) = Reader.Read&lt;int&gt;(5).AggregateMany(
    ///     Add, 0,
    ///     Math.Max, int.MinValue);
    /// </code></example>
    public static (A, B) AggregateMany<T, A, B>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB)
    {
        (A a, B b) = (seedA, seedB);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
        }

        return (a, b);
    }

    /// <summary><c>AggregateMany</c> with 3 folds.</summary>
    public static (A, B, C) AggregateMany<T, A, B, C>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB,
        Func<C, T, C> opC, C seedC)
    {
        (A a, B b, C c) = (seedA, seedB, seedC);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
            c = opC(c, value);
        }

        return (a, b, c);
    }

    /// <summary><c>AggregateMany</c> with 4 folds.</summary>
    public static (A, B, C, D) AggregateMany<T, A, B, C, D>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB,
        Func<C, T, C> opC, C seedC,
        Func<D, T, D> opD, D seedD)
    {
        (A a, B b, C c, D d) = (seedA, seedB, seedC, seedD);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
            c = opC(c, value);
            d = opD(d, value);
        }

        return (a, b, c, d);
    }

    /// <summary><c>AggregateMany</c> with 5 folds.</summary>
    public static (A, B, C, D, E) AggregateMany<T, A, B, C, D, E>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB,
        Func<C, T, C> opC, C seedC,
        Func<D, T, D> opD, D seedD,
        Func<E, T, E> opE, E seedE)
    {
        (A a, B b, C c, D d, E e) = (seedA, seedB, seedC, seedD, seedE);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
            c = opC(c, value);
            d = opD(d, value);
            e = opE(e, value);
        }

        return (a, b, c, d, e);
    }

    /// <summary><c>AggregateMany</c> with 6 folds.</summary>
    public static (A, B, C, D, E, F) AggregateMany<T, A, B, C, D, E, F>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB,
        Func<C, T, C> opC, C seedC,
        Func<D, T, D> opD, D seedD,
        Func<E, T, E> opE, E seedE,
        Func<F, T, F> opF, F seedF)
    {
        (A a, B b, C c, D d, E e, F f) = (seedA, seedB, seedC, seedD, seedE, seedF);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
            c = opC(c, value);
            d = opD(d, value);
            e = opE(e, value);
            f = opF(f, value);
        }

        return (a, b, c, d, e, f);
    }

    /// <summary><c>AggregateMany</c> with 7 folds.</summary>
    public static (A, B, C, D, E, F, G) AggregateMany<T, A, B, C, D, E, F, G>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB,
        Func<C, T, C> opC, C seedC,
        Func<D, T, D> opD, D seedD,
        Func<E, T, E> opE, E seedE,
        Func<F, T, F> opF, F seedF,
        Func<G, T, G> opG, G seedG)
    {
        (A a, B b, C c, D d, E e, F f, G g) = (seedA, seedB, seedC, seedD, seedE, seedF, seedG);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
            c = opC(c, value);
            d = opD(d, value);
            e = opE(e, value);
            f = opF(f, value);
            g = opG(g, value);
        }

        return (a, b, c, d, e, f, g);
    }

    /// <summary><c>AggregateMany</c> with 8 folds.</summary>
    public static (A, B, C, D, E, F, G, H) AggregateMany<T, A, B, C, D, E, F, G, H>(
        this IEnumerable<T> values,
        Func<A, T, A> opA, A seedA,
        Func<B, T, B> opB, B seedB,
        Func<C, T, C> opC, C seedC,
        Func<D, T, D> opD, D seedD,
        Func<E, T, E> opE, E seedE,
        Func<F, T, F> opF, F seedF,
        Func<G, T, G> opG, G seedG,
        Func<H, T, H> opH, H seedH)
    {
        (A a, B b, C c, D d, E e, F f, G g, H h) = (seedA, seedB, seedC, seedD, seedE, seedF, seedG, seedH);

        foreach (T value in values)
        {
            a = opA(a, value);
            b = opB(b, value);
            c = opC(c, value);
            d = opD(d, value);
            e = opE(e, value);
            f = opF(f, value);
            g = opG(g, value);
            h = opH(h, value);
        }

        return (a, b, c, d, e, f, g, h);
    }
}
