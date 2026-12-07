namespace Morfo.Collections;

/// <summary>
/// Applies a function to every element <strong>in place</strong>. The
/// in-place sibling of LINQ's <c>Select</c>, which is right there and
/// allocates a whole second sequence; the alternative is the index loop
/// <c>for (int i = 0; i &lt; values.Count; i++) values[i] = f(values[i]);</c>,
/// written by hand for an operation Java (<c>List.replaceAll</c>), Ruby
/// (<c>map!</c>) and Python (<c>values[:] = map(f, values)</c>) all have
/// under a name.
/// </summary>
/// <remarks>
/// An extension method, like <c>AggregateMany</c>. See
/// docs/modules/collections.md.
/// </remarks>
public static class TransformExtensions
{
    /// <summary>
    /// Replaces every element of <paramref name="values"/> with
    /// <paramref name="f"/> of it, front to back, and returns the same list
    /// so a call can be chained — the caller's list is modified either way.
    /// This is not <c>Select</c>: the element type cannot change. An empty
    /// list comes back unchanged. O(n) calls to <paramref name="f"/>, no
    /// allocation.
    /// </summary>
    /// <example><code>
    /// int[] arr = Reader.ReadLn&lt;int&gt;();
    /// arr.Transform(x =&gt; x * 2);
    /// Writer.Println(arr.Transform(System.Math.Abs));
    /// </code></example>
    public static IList<T> Transform<T>(this IList<T> values, Func<T, T> f)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentNullException.ThrowIfNull(f);

        for (int i = 0; i < values.Count; i++)
            values[i] = f(values[i]);

        return values;
    }
}
