namespace Morfo.Search;

/// <summary>
/// The first position after a value, in a sequence already sorted ascending —
/// the insertion point that puts the value <em>after</em> its equals. The
/// counterpart to <c>LowerBound</c>, and unreachable from
/// <c>List&lt;T&gt;.BinarySearch</c> for the same reason.
/// </summary>
public static class UpperBoundExtensions
{
    /// <summary>
    /// Returns the first index in <paramref name="values"/> whose element is
    /// greater than <paramref name="x"/>, in <c>[0, Count]</c>. The result is
    /// <c>0</c> for an empty sequence and <c>Count</c> when
    /// <paramref name="x"/> is at or above every element.
    /// <paramref name="values"/> must already be sorted ascending; an
    /// unsorted sequence gives an unspecified index, never a throw. O(log n)
    /// comparisons, no allocation.
    /// </summary>
    /// <example><code>
    /// int insertAfterEquals = arr.UpperBound(3);
    /// </code></example>
    public static int UpperBound<T>(this IList<T> values, T x) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(values);

        int lo = 0;
        int hi = values.Count;

        while (lo < hi)
        {
            int mid = lo + ((hi - lo) / 2);
            // `<=`, where LowerBound has `<`: that one comparison is the whole
            // difference between the two bounds.
            if (values[mid].CompareTo(x) <= 0)
                lo = mid + 1;
            else
                hi = mid;
        }

        return lo;
    }

    /// <summary>
    /// Returns the first index in <paramref name="values"/> whose element is
    /// greater than <paramref name="x"/>. Same contract as the
    /// <c>IList&lt;T&gt;</c> overload.
    /// </summary>
    public static int UpperBound<T>(this ReadOnlySpan<T> values, T x) where T : IComparable<T>
    {
        int lo = 0;
        int hi = values.Length;

        while (lo < hi)
        {
            int mid = lo + ((hi - lo) / 2);
            if (values[mid].CompareTo(x) <= 0)
                lo = mid + 1;
            else
                hi = mid;
        }

        return lo;
    }
}
