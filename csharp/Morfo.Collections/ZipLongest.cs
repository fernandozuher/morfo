namespace Morfo.Collections;

/// <summary>
/// Two sequences paired element by element until the <strong>longer</strong>
/// one ends, the shorter side filled with a value the caller gives. LINQ's
/// <c>Zip</c> stops at the shorter; the longer form has no BCL spelling but a
/// loop to the longer length with a bounds check on each side.
/// </summary>
/// <remarks>
/// An extension method, beside <c>Zip</c>, whose tuple shape it takes. See
/// docs/modules/collections.md.
/// </remarks>
public static class ZipLongestExtensions
{
    /// <summary>
    /// Yields <paramref name="a"/> and <paramref name="b"/> paired element by
    /// element as <c>(First, Second)</c>, as many pairs as the longer of the
    /// two has elements, <paramref name="fill"/> standing in for each element
    /// the shorter one lacks. One element type for both sides and the fill.
    /// Both empty yields nothing. Lazy, enumerating each input once, side by
    /// side. O(max(n, m)).
    /// </summary>
    /// <example><code>
    /// foreach (var (x, y) in arr.ZipLongest(other, 0))
    ///     Console.WriteLine($"{x} {y}");
    /// </code></example>
    /// <typeparam name="T">The element type of both sequences and the fill.</typeparam>
    /// <param name="a">The first sequence, whose elements are each pair's <c>First</c>.</param>
    /// <param name="b">The second sequence, whose elements are each pair's <c>Second</c>.</param>
    /// <param name="fill">What stands in for an element of the shorter sequence.</param>
    /// <returns>The pairs, lazily.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="a"/> or <paramref name="b"/> is null.</exception>
    public static IEnumerable<(T First, T Second)> ZipLongest<T>(this IEnumerable<T> a, IEnumerable<T> b, T fill)
    {
        ArgumentNullException.ThrowIfNull(a);
        ArgumentNullException.ThrowIfNull(b);

        return Iterate(a, b, fill);

        static IEnumerable<(T First, T Second)> Iterate(IEnumerable<T> a, IEnumerable<T> b, T fill)
        {
            using IEnumerator<T> left = a.GetEnumerator();
            using IEnumerator<T> right = b.GetEnumerator();
            bool hasLeft = left.MoveNext();
            bool hasRight = right.MoveNext();

            while (hasLeft || hasRight)
            {
                yield return (hasLeft ? left.Current : fill, hasRight ? right.Current : fill);
                if (hasLeft)
                    hasLeft = left.MoveNext();
                if (hasRight)
                    hasRight = right.MoveNext();
            }
        }
    }
}
