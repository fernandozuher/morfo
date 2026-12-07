namespace Morfo.Math;

/// <summary>
/// The smallest and the largest element of a sequence together, in
/// <strong>one</strong> pass. The BCL spelling is two passes,
/// <c>values.Min()</c> and <c>values.Max()</c>, which is right over an array
/// and wrong over a sequence that can be enumerated once — a generator, a
/// stream of lines — where the second pass finds nothing or reads it again.
/// </summary>
/// <remarks>
/// An extension method, like <c>Gcd</c> and <c>Lcm</c>: an operation over a
/// sequence takes the host's chainable form. See docs/modules/math.md.
/// </remarks>
public static class MinMaxExtensions
{
    /// <summary>
    /// Returns the smallest and the largest element of
    /// <paramref name="values"/> as a tuple, enumerating it once. Of equal
    /// elements the <strong>first</strong> met is kept for each answer.
    /// Ordering is <c>IComparable&lt;T&gt;</c>'s, as LINQ's <c>Min</c> and
    /// <c>Max</c> use for a generic <c>T</c>, so <c>double.NaN</c> compares
    /// below every number and is the minimum wherever it stands. O(n)
    /// comparisons, no allocation beyond the enumerator.
    /// </summary>
    /// <example><code>var (lo, hi) = arr.MinMax();</code></example>
    /// <typeparam name="T">The element type, ordered by its own <c>CompareTo</c>.</typeparam>
    /// <param name="values">The elements to scan, at least one.</param>
    /// <returns>The first of the smallest and the first of the largest element.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="values"/> is null.</exception>
    /// <exception cref="InvalidOperationException"><paramref name="values"/> is empty, as LINQ's <c>Min</c> throws on an empty sequence of a value type.</exception>
    public static (T Min, T Max) MinMax<T>(this IEnumerable<T> values) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(values);

        using IEnumerator<T> elements = values.GetEnumerator();
        if (!elements.MoveNext())
            throw new InvalidOperationException("Sequence contains no elements");

        T min = elements.Current;
        T max = min;
        while (elements.MoveNext())
        {
            T current = elements.Current;
            if (current.CompareTo(min) < 0)
                min = current;
            else if (current.CompareTo(max) > 0)
                max = current;
        }

        return (min, max);
    }
}
