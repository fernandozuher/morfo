namespace Morfo.Strings;

/// <summary>
/// A string written a number of times over, as a new string. The BCL has
/// <c>new string(c, n)</c> for a single <c>char</c> and nothing for a
/// string: the spelling is <c>string.Concat(Enumerable.Repeat(s, n))</c>,
/// an enumerable of <c>n</c> references and a builder to join them.
/// </summary>
/// <remarks>
/// An extension method: every other string operation in the BCL hangs off
/// the string. See docs/modules/strings.md.
/// </remarks>
public static class RepeatExtensions
{
    // string.MaxLength, which the BCL keeps internal. Between it and
    // int.MaxValue string.Create throws OverflowException, not what is
    // documented below.
    private const int MaxStringLength = 0x3FFFFFDF;

    /// <summary>
    /// Returns <paramref name="s"/> written <paramref name="n"/> times:
    /// <c>"ab".Repeat(3)</c> is <c>"ababab"</c>. <c>n == 0</c> gives the empty
    /// string; a negative <paramref name="n"/> throws
    /// <c>ArgumentOutOfRangeException</c>; a result longer than a .NET string
    /// can be throws <c>OutOfMemoryException</c>, as <c>string.Concat</c>
    /// does. O(len(s) · n), one allocation: the result is written straight
    /// into its own buffer.
    /// </summary>
    /// <example><code>Console.WriteLine("-".Repeat(width));</code></example>
    /// <param name="s">The string to repeat.</param>
    /// <param name="n">How many times, at least 0.</param>
    /// <returns><paramref name="s"/> written <paramref name="n"/> times.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="s"/> is null.</exception>
    /// <exception cref="ArgumentOutOfRangeException"><paramref name="n"/> is negative.</exception>
    /// <exception cref="OutOfMemoryException">The result would be longer than a string can be.</exception>
    public static string Repeat(this string s, int n)
    {
        ArgumentNullException.ThrowIfNull(s);
        ArgumentOutOfRangeException.ThrowIfNegative(n);

        long length = (long)s.Length * n;
        if (length == 0)
            return string.Empty;
        if (length > MaxStringLength)
            throw new OutOfMemoryException();

        return string.Create((int)length, s, static (destination, s) =>
        {
            for (int i = 0; i < destination.Length; i += s.Length)
                s.CopyTo(destination[i..]);
        });
    }
}
