namespace Morfo.Strings;

/// <summary>
/// A string backwards, by <c>Rune</c> — by Unicode scalar value — as a new
/// string. The BCL spelling is <c>new string(s.Reverse().ToArray())</c>,
/// which goes through LINQ's <c>Enumerable.Reverse</c> over the string's
/// <c>char</c>s: UTF-16 code units, so a character outside the Basic
/// Multilingual Plane — an emoji — comes back as its two halves in the wrong
/// order, two lone surrogates where there was one character.
/// </summary>
/// <remarks>
/// An extension method on <c>string</c>. With both <c>System.Linq</c> and
/// <c>Morfo.Strings</c> imported, <c>s.Reverse()</c> on a <c>string</c>
/// binds here: an exact receiver type beats LINQ's conversion to
/// <c>IEnumerable&lt;char&gt;</c>. See docs/modules/strings.md.
/// </remarks>
public static class ReverseExtensions
{
    /// <summary>
    /// Returns <paramref name="s"/> backwards, keeping each surrogate pair
    /// whole and in order, so <c>"héllo".Reverse()</c> is <c>"olléh"</c> and
    /// an emoji survives. A lone surrogate — malformed UTF-16 — is moved as
    /// the single unit it is, never replaced. Combining marks are not kept
    /// with their base: a grapheme cluster reverses into its parts, the
    /// caveat every host's own reverse carries. O(n), one allocation.
    /// </summary>
    /// <example><code>string mirrored = Reader.Read&lt;string&gt;().Reverse();</code></example>
    /// <param name="s">The string to reverse; never modified.</param>
    /// <returns><paramref name="s"/> with its code points in reverse order.</returns>
    /// <exception cref="ArgumentNullException"><paramref name="s"/> is null.</exception>
    public static string Reverse(this string s)
    {
        ArgumentNullException.ThrowIfNull(s);

        return string.Create(s.Length, s, static (destination, s) =>
        {
            int j = 0;
            for (int i = s.Length - 1; i >= 0; i--)
            {
                if (i > 0 && char.IsLowSurrogate(s[i]) && char.IsHighSurrogate(s[i - 1]))
                {
                    destination[j++] = s[i - 1];
                    destination[j++] = s[i];
                    i--;
                }
                else
                {
                    destination[j++] = s[i];
                }
            }
        });
    }
}
