namespace Morfo.Search;

/// <summary>
/// The first position not before a value, in a sequence already sorted
/// ascending — the insertion point that puts the value <em>before</em> its
/// equals. Reads no input — compose it with <c>Morfo.IO.Reader</c>.
/// </summary>
/// <remarks>
/// <para>
/// The BCL's binary searches answer a different question.
/// <c>List&lt;T&gt;.BinarySearch</c>, <c>Array.BinarySearch</c> and
/// <c>MemoryExtensions.BinarySearch</c> all return <em>some</em> index of an
/// equal element — unspecified which, when there are several — and the
/// bitwise complement of the insertion point when there is none. Two things
/// follow at every call site: the <c>if (i &lt; 0) i = ~i;</c> correction,
/// and the fact that even a hit is not the <em>first</em> equal element, so
/// counting a run or inserting before its equals is still wrong.
/// dotnet/runtime #111500 is open on exactly this; nothing is agreed.
/// </para>
/// <para>
/// An extension method, like <c>AggregateMany</c>: the BCL's own searches
/// hang off the sequence, so this takes the host's chainable form. See
/// docs/modules/search.md.
/// </para>
/// </remarks>
public static class LowerBoundExtensions
{
    /// <summary>
    /// Returns the first index in <paramref name="values"/> whose element is
    /// not less than <paramref name="x"/>, in <c>[0, Count]</c>. The result
    /// is <c>0</c> for an empty sequence and <c>Count</c> when
    /// <paramref name="x"/> is above every element, so
    /// <c>[LowerBound(x), UpperBound(x))</c> is exactly the run of elements
    /// equal to <paramref name="x"/>. <paramref name="values"/> must already
    /// be sorted ascending; an unsorted sequence gives an unspecified index,
    /// never a throw. O(log n) comparisons, no allocation.
    /// </summary>
    /// <example><code>
    /// int[] arr = Reader.ReadLn&lt;int&gt;();
    /// System.Array.Sort(arr);
    /// int howManyThrees = arr.UpperBound(3) - arr.LowerBound(3);
    /// </code></example>
    public static int LowerBound<T>(this IList<T> values, T x) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(values);

        int lo = 0;
        int hi = values.Count;

        while (lo < hi)
        {
            // `lo + (hi - lo) / 2`, never `(lo + hi) / 2`: the sum overflows
            // on an array longer than int.MaxValue / 2, and the midpoint
            // lands negative.
            int mid = lo + ((hi - lo) / 2);
            if (values[mid].CompareTo(x) < 0)
                lo = mid + 1;
            else
                hi = mid;
        }

        return lo;
    }

    /// <summary>
    /// Returns the first index in <paramref name="values"/> whose element is
    /// not less than <paramref name="x"/>. Same contract as the
    /// <c>IList&lt;T&gt;</c> overload.
    /// </summary>
    public static int LowerBound<T>(this ReadOnlySpan<T> values, T x) where T : IComparable<T>
    {
        int lo = 0;
        int hi = values.Length;

        while (lo < hi)
        {
            int mid = lo + ((hi - lo) / 2);
            if (values[mid].CompareTo(x) < 0)
                lo = mid + 1;
            else
                hi = mid;
        }

        return lo;
    }
}
