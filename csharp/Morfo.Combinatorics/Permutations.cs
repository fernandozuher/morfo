namespace Morfo.Combinatorics;

/// <summary>
/// Every ordered selection of <c>r</c> elements, lazily. The counterpart to
/// <c>Combinations</c>, and missing from the BCL for the same reason: LINQ
/// has no enumerator of arrangements, so the fold is a hand-written
/// recursion with a <c>used[]</c> flag array at every call site.
/// </summary>
public static class PermutationsExtensions
{
    /// <summary>
    /// Yields every ordered arrangement of <paramref name="r"/> elements of
    /// <paramref name="values"/>, <strong>by position and not by value</strong>:
    /// a repeated element yields repeated arrangements, exactly as Python's
    /// <c>itertools.permutations</c> does, and in lexicographic order of the
    /// input's own positions — the input is never sorted. <c>r == 0</c>
    /// yields exactly one empty arrangement; <paramref name="r"/> above the
    /// length yields nothing rather than failing; a negative
    /// <paramref name="r"/> throws. Lazy, and
    /// <strong>each item is a fresh array</strong>, so collecting the
    /// sequence is safe.
    /// </summary>
    /// <example><code>
    /// foreach (int[] order in arr.Permutations(arr.Length))
    ///     Writer.Println(order);
    /// </code></example>
    public static IEnumerable<T[]> Permutations<T>(this IEnumerable<T> values, int r)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentOutOfRangeException.ThrowIfNegative(r);

        return Iterate(values, r);

        static IEnumerable<T[]> Iterate(IEnumerable<T> input, int r)
        {
            T[] source = input.ToArray();
            int n = source.Length;

            if (r > n)
                yield break;

            // itertools' own index/cycle enumerator: `indices` is a working
            // permutation of every position and the answer is its first r,
            // while `cycles[i]` counts down how many positions are still to
            // pass through slot i. It walks the arrangements with O(1) work
            // apiece and no recursion, so nothing but the yielded array is
            // allocated per item.
            int[] indices = new int[n];
            for (int i = 0; i < n; i++)
                indices[i] = i;

            int[] cycles = new int[r];
            for (int i = 0; i < r; i++)
                cycles[i] = n - i;

            yield return Take(source, indices, r);

            while (n > 0)
            {
                bool advanced = false;

                for (int i = r - 1; i >= 0; i--)
                {
                    cycles[i]--;
                    if (cycles[i] == 0)
                    {
                        // Slot i is exhausted: rotate its candidates left by
                        // one, putting the element it held at the back, and
                        // carry to the slot on its left.
                        int first = indices[i];
                        for (int k = i; k < n - 1; k++)
                            indices[k] = indices[k + 1];
                        indices[n - 1] = first;
                        cycles[i] = n - i;
                    }
                    else
                    {
                        int j = cycles[i];
                        (indices[i], indices[n - j]) = (indices[n - j], indices[i]);
                        yield return Take(source, indices, r);
                        advanced = true;
                        break;
                    }
                }

                if (!advanced)
                    yield break;
            }
        }
    }

    private static T[] Take<T>(T[] source, int[] indices, int r)
    {
        T[] arrangement = new T[r];
        for (int i = 0; i < r; i++)
            arrangement[i] = source[indices[i]];
        return arrangement;
    }
}
