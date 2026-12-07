using System.Runtime.InteropServices;

namespace Morfo.Collections;

/// <summary>
/// Frequency counting over an already-materialized collection. Reads no
/// input — compose it with <c>Morfo.IO.Reader</c>.
/// </summary>
/// <remarks>
/// LINQ's <c>CountBy</c> (.NET 9+) yields a lazy
/// <c>IEnumerable&lt;KeyValuePair&lt;T, int&gt;&gt;</c>, so using it as a
/// frequency map costs an extra <c>.ToDictionary()</c>; this returns one
/// directly. See docs/modules/collections.md.
/// </remarks>
public static class Counter
{
    /// <summary>
    /// Returns a frequency map of the values in <paramref name="values"/>.
    /// Reads no input of its own.
    /// </summary>
    /// <example><code>
    /// var freq = Counter.Of(Reader.ReadLn&lt;int, int[]&gt;());
    /// var freq2 = Counter.Of(Reader.Read&lt;int&gt;(5));
    /// </code></example>
    public static Dictionary<T, int> Of<T>(IEnumerable<T> values) where T : notnull
    {
        var counts = new Dictionary<T, int>();
        foreach (var v in values)
        {
            // One hash lookup, not two. `counts[v] = counts.GetValueOrDefault(v) + 1`
            // probes for the read and probes again for the write; this returns a
            // ref into the bucket — already zero when the key is new — and the
            // increment writes straight through it.
            ref int count = ref CollectionsMarshal.GetValueRefOrAddDefault(counts, v, out _);
            count++;
        }
        return counts;
    }
}
