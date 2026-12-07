namespace Morfo.Collections;

/// <summary>
/// Whether a sequence is already in ascending order. The BCL has no such
/// question: the fold is <c>values.Zip(values.Skip(1)).All(…)</c>, which
/// enumerates the sequence twice and only works on one it can replay, or an
/// index loop with an <c>n - 1</c> bound and an empty case to get right.
/// </summary>
/// <remarks>
/// An extension method, like <c>AggregateMany</c>: a question about a
/// sequence takes the host's chainable form. See
/// docs/modules/collections.md.
/// </remarks>
public static class IsSortedExtensions
{
    /// <summary>
    /// Returns whether every element of <paramref name="values"/> is at least
    /// its predecessor. Non-strict, so equal neighbours are sorted, and an
    /// empty or single-element sequence is sorted. Enumerates
    /// <paramref name="values"/> once and stops at the first pair out of
    /// order, so a once-only source is safe. O(n) comparisons, no allocation.
    /// Ordering is <c>IComparable&lt;T&gt;</c>'s, not the <c>&lt;</c>
    /// operator's, which is the one place C# parts from the ports that use
    /// <c>&lt;</c>: <c>double.NaN</c> compares below every number there
    /// rather than beside none of them, so <c>{ NaN, 1.0 }</c> is sorted here
    /// and <c>{ 1.0, NaN }</c> is not.
    /// </summary>
    /// <example><code>
    /// if (!Reader.ReadLn&lt;int&gt;().IsSorted())
    ///     Writer.Println("out of order");
    /// </code></example>
    public static bool IsSorted<T>(this IEnumerable<T> values) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(values);

        using IEnumerator<T> elements = values.GetEnumerator();
        if (!elements.MoveNext())
            return true;

        T previous = elements.Current;
        while (elements.MoveNext())
        {
            T current = elements.Current;
            if (current.CompareTo(previous) < 0)
                return false;
            previous = current;
        }

        return true;
    }

    /// <summary>
    /// Returns whether <paramref name="values"/> is in the order a sort with
    /// <paramref name="cmp"/> would produce — <c>Array.Sort(arr, cmp)</c> or
    /// <c>List&lt;T&gt;.Sort(cmp)</c> — so <c>cmp(previous, current)</c> must
    /// not be positive for any neighbouring pair. Non-strict, so equal
    /// neighbours are sorted, and an empty or single-element sequence is
    /// sorted without <paramref name="cmp"/> being called. The element type
    /// need not be <c>IComparable&lt;T&gt;</c>. Enumerates
    /// <paramref name="values"/> once and stops at the first pair out of
    /// order. O(n) comparisons, no allocation.
    /// </summary>
    /// <example><code>
    /// bool descending = arr.IsSorted((a, b) =&gt; b.CompareTo(a));
    /// </code></example>
    /// <typeparam name="T">The element type.</typeparam>
    /// <param name="values">The sequence to inspect.</param>
    /// <param name="cmp">The ordering to check against, shaped as <c>Array.Sort</c>'s.</param>
    /// <returns>Whether no element is ordered before the one before it.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="values"/> or <paramref name="cmp"/> is null.</exception>
    public static bool IsSorted<T>(this IEnumerable<T> values, Comparison<T> cmp)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentNullException.ThrowIfNull(cmp);

        using IEnumerator<T> elements = values.GetEnumerator();
        if (!elements.MoveNext())
            return true;

        T previous = elements.Current;
        while (elements.MoveNext())
        {
            T current = elements.Current;
            if (cmp(previous, current) > 0)
                return false;
            previous = current;
        }

        return true;
    }
}
