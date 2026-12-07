namespace Morfo.Collections;

/// <summary>
/// Every consecutive run of a fixed size, sliding by one. LINQ's
/// <c>Chunk</c> (.NET 6+) is the non-overlapping cut and is why no
/// <c>Chunk</c> is ported here; the overlapping one has no BCL spelling, and
/// the fold — <c>Enumerable.Range(0, n - size + 1).Select(i =&gt;
/// values.Skip(i).Take(size))</c> — is quadratic.
/// </summary>
/// <remarks>
/// An extension method, beside <c>Chunk</c>, whose shape it takes. See
/// docs/modules/collections.md.
/// </remarks>
public static class WindowsExtensions
{
    /// <summary>
    /// Yields every run of <paramref name="size"/> consecutive elements of
    /// <paramref name="values"/>, sliding by one, so each run overlaps the
    /// one before it by <c>size - 1</c> elements and there are
    /// <c>count - size + 1</c> of them. A sequence shorter than
    /// <paramref name="size"/> — the empty one included — yields nothing;
    /// a <paramref name="size"/> below 1 throws. Lazy, enumerating
    /// <paramref name="values"/> once through a ring buffer, so an endless
    /// source works. <strong>Each window is a fresh array</strong>, never the
    /// buffer itself, so collecting them is safe. O(size) per item.
    /// </summary>
    /// <example><code>
    /// foreach (int[] pair in Reader.ReadLn&lt;int&gt;().Windows(2))
    ///     Writer.Println(pair[1] - pair[0]);
    /// </code></example>
    public static IEnumerable<T[]> Windows<T>(this IEnumerable<T> values, int size)
    {
        ArgumentNullException.ThrowIfNull(values);
        ArgumentOutOfRangeException.ThrowIfLessThan(size, 1);

        return Iterate(values, size);

        static IEnumerable<T[]> Iterate(IEnumerable<T> input, int size)
        {
            // A ring of `size` elements: once it is full every further element
            // overwrites the oldest, and `start` is where the window begins.
            // It starts as a list, not `new T[size]`: the size is the caller's
            // and may be far larger than the sequence, which yields nothing
            // then and must not ask for that much memory first.
            List<T> firsts = [];
            T[]? ring = null;
            int start = 0;

            foreach (T value in input)
            {
                if (ring is null)
                {
                    firsts.Add(value);
                    if (firsts.Count < size)
                        continue;
                    ring = [.. firsts];
                    firsts.Clear();
                }
                else
                {
                    ring[start] = value;
                    start = (start + 1) % size;
                }

                T[] window = new T[size];
                for (int i = 0; i < size; i++)
                    window[i] = ring[(start + i) % size];
                yield return window;
            }
        }
    }
}
