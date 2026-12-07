namespace Morfo.Strings;

/// <summary>
/// A string with one position replaced, as a new string — the operation C#'s
/// immutable <c>string</c> makes the caller spell as
/// <c>new StringBuilder(s) { [i] = c }.ToString()</c>: three lines and a
/// whole second object to change one <c>char</c>.
/// </summary>
/// <remarks>
/// An extension method: every other string operation in the BCL hangs off the
/// string, so this takes the same chainable form. See
/// docs/modules/strings.md.
/// </remarks>
public static class WithCharAtExtensions
{
    /// <summary>
    /// Returns <paramref name="s"/> with the character at
    /// <paramref name="index"/> replaced by <paramref name="c"/>.
    /// <paramref name="s"/> itself is never modified — the name says so.
    /// <paramref name="index"/> counts <c>char</c>s, C#'s own string unit,
    /// and is never counted from the end: a negative one throws rather than
    /// wrapping, and so does one at or past the length. O(n), one allocation
    /// — the result is written straight into its own buffer, with no builder
    /// in between.
    /// </summary>
    /// <example><code>
    /// string masked = Reader.Read&lt;string&gt;().WithCharAt(0, '*');
    /// </code></example>
    public static string WithCharAt(this string s, int index, char c)
    {
        ArgumentNullException.ThrowIfNull(s);
        ArgumentOutOfRangeException.ThrowIfNegative(index);
        ArgumentOutOfRangeException.ThrowIfGreaterThanOrEqual(index, s.Length);

        return string.Create(s.Length, (s, index, c), static (destination, state) =>
        {
            state.s.CopyTo(destination);
            destination[state.index] = state.c;
        });
    }
}
