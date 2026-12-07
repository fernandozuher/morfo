namespace Morfo.Strings;

/// <summary>
/// A string with only the <strong>first</strong> occurrence of a substring
/// replaced. The BCL's <c>Replace</c> replaces every occurrence and takes no
/// count; replacing one is a <c>Regex</c> with a count, or an
/// <c>IndexOf</c> and two slices with a not-found case to remember.
/// </summary>
/// <remarks>
/// An extension method, beside <c>Replace</c>, whose argument order it
/// keeps. <c>replace_all</c> is not ported: <c>Replace</c> is it. See
/// docs/modules/strings.md.
/// </remarks>
public static class ReplaceFirstExtensions
{
    /// <summary>
    /// Returns <paramref name="s"/> with its first occurrence of
    /// <paramref name="old"/> replaced by <paramref name="nw"/>, or
    /// <paramref name="s"/> itself when there is none, as <c>Replace</c>
    /// returns its receiver. Matching is literal and ordinal — never a pattern,
    /// never culture-sensitive — as <c>Replace(string, string)</c> is. An empty
    /// <paramref name="old"/> throws <c>ArgumentException</c>, as
    /// <c>Replace</c> does. O(len(s) · len(old)) worst case for the search, one
    /// allocation for the result.
    /// </summary>
    /// <example><code>string fixedLine = line.ReplaceFirst("l", "L");</code></example>
    /// <param name="s">The string to search; never modified.</param>
    /// <param name="old">The text to find, not empty.</param>
    /// <param name="nw">The text to put in its place.</param>
    /// <returns>The string with the first match replaced.</returns>
    /// <exception cref="ArgumentNullException">An argument is null.</exception>
    /// <exception cref="ArgumentException"><paramref name="old"/> is empty.</exception>
    public static string ReplaceFirst(this string s, string old, string nw)
    {
        ArgumentNullException.ThrowIfNull(s);
        ArgumentException.ThrowIfNullOrEmpty(old);
        ArgumentNullException.ThrowIfNull(nw);

        int at = s.IndexOf(old, StringComparison.Ordinal);
        if (at < 0)
            return s;

        return string.Concat(s.AsSpan(0, at), nw, s.AsSpan(at + old.Length));
    }
}
