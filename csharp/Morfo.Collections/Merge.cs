namespace Morfo.Collections;

/// <summary>
/// Two sequences already sorted ascending, merged into one sorted sequence in
/// linear time. The BCL has no merge: the spelling is
/// <c>a.Concat(b).Order()</c>, which sorts again from scratch,
/// O((n + m) log (n + m)) for an O(n + m) job.
/// </summary>
/// <remarks>
/// An extension method, beside LINQ's <c>Concat</c>, whose shape it takes.
/// See docs/modules/collections.md.
/// </remarks>
public static class MergeExtensions
{
    /// <summary>
    /// Yields every element of <paramref name="a"/> and
    /// <paramref name="b"/>, both <strong>already sorted ascending</strong>,
    /// in ascending order, without sorting again. Stable: of two equal
    /// elements the one from <paramref name="a"/> comes first, as
    /// <c>std::merge</c> does. Ordering is <c>IComparable&lt;T&gt;</c>'s, as
    /// LINQ's <c>Order</c> uses. If either input is not sorted the result is
    /// in an unspecified order, never an exception. Lazy: each input is
    /// enumerated once, side by side, as the result is, and neither is
    /// modified. O(n + m) comparisons, no allocation beyond the two
    /// enumerators.
    /// </summary>
    /// <example><code>int[] all = evens.Merge(odds).ToArray();</code></example>
    /// <typeparam name="T">The element type, ordered by its own <c>CompareTo</c>.</typeparam>
    /// <param name="a">The first sorted sequence; its elements win ties.</param>
    /// <param name="b">The second sorted sequence.</param>
    /// <returns>The elements of both, in ascending order, lazily.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="a"/> or <paramref name="b"/> is null.</exception>
    public static IEnumerable<T> Merge<T>(this IEnumerable<T> a, IEnumerable<T> b) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(a);
        ArgumentNullException.ThrowIfNull(b);

        return Iterate(a, b);

        static IEnumerable<T> Iterate(IEnumerable<T> a, IEnumerable<T> b)
        {
            using IEnumerator<T> left = a.GetEnumerator();
            using IEnumerator<T> right = b.GetEnumerator();
            bool hasLeft = left.MoveNext();
            bool hasRight = right.MoveNext();

            while (hasLeft && hasRight)
            {
                if (right.Current.CompareTo(left.Current) < 0)
                {
                    yield return right.Current;
                    hasRight = right.MoveNext();
                }
                else
                {
                    yield return left.Current;
                    hasLeft = left.MoveNext();
                }
            }

            for (; hasLeft; hasLeft = left.MoveNext())
                yield return left.Current;
            for (; hasRight; hasRight = right.MoveNext())
                yield return right.Current;
        }
    }
}
