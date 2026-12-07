namespace Morfo.Combinatorics;

/// <summary>
/// The previous arrangement in lexicographic order, in place — the mirror of
/// <c>NextPermutation</c>, every comparison turned around.
/// </summary>
public static class PrevPermutationExtensions
{
    /// <summary>
    /// Rearranges <paramref name="values"/> in place into the previous
    /// arrangement in lexicographic order and reports whether there was one.
    /// When there is not — <paramref name="values"/> already ascending — it
    /// is left <strong>wrapped around</strong> to descending and the result
    /// is <c>false</c>. An empty or single-element sequence is left alone and
    /// answers <c>false</c>. Duplicates are handled: each distinct
    /// arrangement is visited once. Amortized O(1) swaps per call, O(n) worst
    /// case, no allocation.
    /// </summary>
    /// <example><code>
    /// int[] arr = Reader.ReadLn&lt;int&gt;();
    /// System.Array.Sort(arr);
    /// System.Array.Reverse(arr);
    /// do { Writer.Println(arr); } while (arr.PrevPermutation());
    /// </code></example>
    public static bool PrevPermutation<T>(this IList<T> values) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(values);

        int n = values.Count;
        if (n < 2)
            return false;

        // The rightmost position whose element is above its neighbour: the
        // suffix past it is ascending and so has no previous arrangement of
        // its own.
        int pivot = n - 2;
        while (pivot >= 0 && values[pivot].CompareTo(values[pivot + 1]) <= 0)
            pivot--;

        if (pivot < 0)
        {
            NextPermutationExtensions.ReverseRange(values, 0, n - 1);
            return false;
        }

        int predecessor = n - 1;
        while (values[predecessor].CompareTo(values[pivot]) >= 0)
            predecessor--;

        (values[pivot], values[predecessor]) = (values[predecessor], values[pivot]);
        NextPermutationExtensions.ReverseRange(values, pivot + 1, n - 1);
        return true;
    }
}
