namespace Morfo.Combinatorics;

/// <summary>
/// The next arrangement in lexicographic order, in place — C++'s
/// <c>std::next_permutation</c>, which the BCL has no answer to at all.
/// </summary>
/// <remarks>
/// It answers a different question from <c>Permutations</c>, which is why
/// both are here: <c>Permutations</c> enumerates from the outside and needs
/// O(n!) time to reach the end, while this steps one arrangement at a time
/// inside a loop the caller already has, allocating nothing. See
/// docs/modules/combinatorics.md.
/// </remarks>
public static class NextPermutationExtensions
{
    /// <summary>
    /// Rearranges <paramref name="values"/> in place into the next
    /// arrangement in lexicographic order and reports whether there was one.
    /// When there is not — <paramref name="values"/> already descending —
    /// it is left <strong>wrapped around</strong> to ascending and the result
    /// is <c>false</c>, which is what makes the do-while loop over every
    /// arrangement terminate on the sequence it started from. An empty or
    /// single-element sequence is left alone and answers <c>false</c>.
    /// Duplicates are handled: each distinct arrangement is visited once.
    /// Amortized O(1) swaps per call, O(n) worst case, no allocation.
    /// </summary>
    /// <example><code>
    /// int[] arr = Reader.ReadLn&lt;int&gt;();
    /// System.Array.Sort(arr);
    /// do { Writer.Println(arr); } while (arr.NextPermutation());
    /// </code></example>
    public static bool NextPermutation<T>(this IList<T> values) where T : IComparable<T>
    {
        ArgumentNullException.ThrowIfNull(values);

        int n = values.Count;
        if (n < 2)
            return false;

        // The rightmost position whose element is below its neighbour: the
        // suffix past it is descending and so has no next arrangement of its
        // own.
        int pivot = n - 2;
        while (pivot >= 0 && values[pivot].CompareTo(values[pivot + 1]) >= 0)
            pivot--;

        if (pivot < 0)
        {
            ReverseRange(values, 0, n - 1);
            return false;
        }

        // The rightmost element above the pivot. The suffix is descending, so
        // this is also the smallest such element, and swapping it in keeps
        // the suffix descending.
        int successor = n - 1;
        while (values[successor].CompareTo(values[pivot]) <= 0)
            successor--;

        (values[pivot], values[successor]) = (values[successor], values[pivot]);
        ReverseRange(values, pivot + 1, n - 1);
        return true;
    }

    /// <summary>
    /// Reverses <c>values[from..to]</c> inclusive, in place. Shared with
    /// <c>PrevPermutation</c>, whose step is this one mirrored.
    /// </summary>
    internal static void ReverseRange<T>(IList<T> values, int from, int to)
    {
        while (from < to)
        {
            (values[from], values[to]) = (values[to], values[from]);
            from++;
            to--;
        }
    }
}
