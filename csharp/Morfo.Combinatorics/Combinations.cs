namespace Morfo.Combinatorics;

/// <summary>
/// Every unordered selection of <c>r</c> elements, lazily. The BCL ships no
/// combinatorics at all, so the alternative is the nested-loop enumerator
/// written by hand at every call site — one loop level per <c>r</c>, which
/// only works when <c>r</c> is a literal.
/// </summary>
/// <remarks>
/// An extension method, like LINQ's own <c>Chunk</c>: an operator over a
/// sequence takes the host's chainable form. See
/// docs/modules/combinatorics.md.
/// </remarks>
public static class CombinationsExtensions
{
    /// <summary>
    /// Yields every selection of <paramref name="r"/> elements of
    /// <paramref name="values"/>, <strong>by position and not by value</strong>:
    /// a repeated element yields repeated selections, exactly as Python's
    /// <c>itertools.combinations</c> does. Positions rise within a selection
    /// and selections come in lexicographic order of those positions, so the
    /// input's own order is what the output follows — the input is never
    /// sorted. <c>r == 0</c> yields exactly one empty selection;
    /// <paramref name="r"/> above the length yields nothing, which is an
    /// empty sequence rather than a failure; a negative
    /// <paramref name="r"/> throws. Lazy, since the count is C(n, r) and not
    /// materializing it is the point — but <paramref name="values"/> is read
    /// into an array on the first step, so a once-only source is safe.
    /// <strong>Each item is a fresh array</strong>, never a reused buffer, so
    /// <c>.ToList()</c> over the result is not N copies of the last selection.
    /// </summary>
    /// <example><code>
    /// foreach (int[] pair in Reader.ReadLn&lt;int&gt;().Combinations(2))
    ///     Writer.Println(pair);
    /// </code></example>
    public static IEnumerable<T[]> Combinations<T>(this IEnumerable<T> values, int r)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentOutOfRangeException.ThrowIfNegative(r);

        // The validation runs at the call, not at the first MoveNext, which is
        // why the iterator is a second method — LINQ's own shape.
        return Iterate(values, r);

        static IEnumerable<T[]> Iterate(IEnumerable<T> input, int r)
        {
            T[] source = input.ToArray();
            int n = source.Length;

            if (r > n)
                yield break;

            // The positions of the current selection, starting at 0, 1, … r-1.
            int[] indices = new int[r];
            for (int i = 0; i < r; i++)
                indices[i] = i;

            while (true)
            {
                T[] selection = new T[r];
                for (int i = 0; i < r; i++)
                    selection[i] = source[indices[i]];
                yield return selection;

                // Find the rightmost position not yet at its ceiling; when
                // there is none — r == 0 included — the enumeration is done.
                int p = r - 1;
                while (p >= 0 && indices[p] == p + n - r)
                    p--;
                if (p < 0)
                    yield break;

                indices[p]++;
                for (int i = p + 1; i < r; i++)
                    indices[i] = indices[i - 1] + 1;
            }
        }
    }
}
