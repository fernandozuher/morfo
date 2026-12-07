namespace Morfo.Collections;

/// <summary>
/// A sequence cut into its runs: consecutive elements stay together while a
/// predicate holds for each neighbouring pair. LINQ's <c>Chunk</c> cuts by
/// size and <c>GroupBy</c> gathers by key across the whole sequence; the
/// run-by-run cut has no BCL spelling, and its loop — a list of runs, the
/// last one looked up, a new run opened when the neighbour differs — is the
/// easiest place to drop the final run.
/// </summary>
/// <remarks>
/// An extension method, beside <c>Chunk</c>, whose shape it takes. See
/// docs/modules/collections.md.
/// </remarks>
public static class ChunkByExtensions
{
    /// <summary>
    /// Yields the runs of <paramref name="values"/>, each a fresh array in
    /// the input's order: a new run starts wherever
    /// <c>same(previous, current)</c> is false, so <c>1 1 2 3 3</c> with
    /// equality gives <c>[1 1] [2] [3 3]</c>. The predicate is
    /// <strong>binary</strong>, on two neighbours, as Rust's and C++'s
    /// <c>chunk_by</c> take it; a key is the common case,
    /// <c>(a, b) =&gt; Key(a) == Key(b)</c>. It is called <c>n - 1</c> times,
    /// once per neighbouring pair, and never on an empty or one-element
    /// sequence; an empty <paramref name="values"/> yields nothing. Lazy,
    /// enumerating <paramref name="values"/> once and yielding each run as
    /// soon as the element after it shows it has ended. O(n).
    /// </summary>
    /// <example><code>
    /// foreach (int[] run in arr.ChunkBy((a, b) =&gt; a % 2 == b % 2))
    ///     Writer.Println(run);
    /// </code></example>
    /// <typeparam name="T">The element type.</typeparam>
    /// <param name="values">The sequence to cut.</param>
    /// <param name="same">Whether two neighbours, the earlier first, belong to one run.</param>
    /// <returns>The runs, in order, each a new array.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="values"/> or <paramref name="same"/> is null.</exception>
    public static IEnumerable<T[]> ChunkBy<T>(this IEnumerable<T> values, Func<T, T, bool> same)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentNullException.ThrowIfNull(same);

        return Iterate(values, same);

        static IEnumerable<T[]> Iterate(IEnumerable<T> values, Func<T, T, bool> same)
        {
            using IEnumerator<T> elements = values.GetEnumerator();
            if (!elements.MoveNext())
                yield break;

            List<T> run = [elements.Current];
            while (elements.MoveNext())
            {
                T current = elements.Current;
                if (!same(run[^1], current))
                {
                    yield return [.. run];
                    run.Clear();
                }
                run.Add(current);
            }

            yield return [.. run];
        }
    }
}
