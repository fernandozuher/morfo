namespace Morfo.Collections;

/// <summary>
/// <c>k</c> elements drawn without replacement, leaving the caller's
/// collection alone. The BCL's nearest offers are
/// <c>Random.Shared.GetItems</c>, which draws <em>with</em> replacement and
/// so may hand back the same element twice, and
/// <c>Random.Shared.Shuffle(arr)</c> followed by a slice — which reorders the
/// caller's data as a side effect and costs O(n) where O(k) is available.
/// </summary>
/// <remarks>
/// An extension method, like <c>AggregateMany</c>. Randomness is
/// <c>Random.Shared</c>'s, so this is <strong>not</strong> suitable where
/// unpredictability matters. See docs/modules/collections.md.
/// </remarks>
public static class SampleExtensions
{
    /// <summary>
    /// Returns <paramref name="k"/> distinct elements of
    /// <paramref name="values"/>, chosen uniformly without replacement, in a
    /// uniformly random order. <strong>Never reorders
    /// <paramref name="values"/></strong>, which is what separates it from the
    /// shuffle-then-slice fold. <c>k == 0</c> gives an empty array; a
    /// <paramref name="k"/> below 0 or above the count throws. O(k) expected
    /// time: a partial Fisher–Yates whose swaps are recorded in a map of at
    /// most <paramref name="k"/> entries rather than in a copy of the input.
    /// </summary>
    /// <example><code>
    /// int[] three = Reader.ReadLn&lt;int&gt;().Sample(3);
    /// </code></example>
    public static T[] Sample<T>(this IReadOnlyList<T> values, int k)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentOutOfRangeException.ThrowIfNegative(k);
        ArgumentOutOfRangeException.ThrowIfGreaterThan(k, values.Count);

        int n = values.Count;
        T[] sample = new T[k];

        // Fisher–Yates over a virtual copy of the input: `moved` holds the
        // positions the shuffle has written to, and every position absent from
        // it still holds its own index. That is what keeps the caller's
        // collection untouched without copying it, and the cost at O(k)
        // rather than O(n).
        Dictionary<int, int> moved = new(k);

        for (int i = 0; i < k; i++)
        {
            int j = Random.Shared.Next(i, n);
            sample[i] = values[moved.TryGetValue(j, out int atJ) ? atJ : j];
            moved[j] = moved.TryGetValue(i, out int atI) ? atI : i;
        }

        return sample;
    }
}
