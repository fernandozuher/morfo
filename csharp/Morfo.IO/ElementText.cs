using System.Globalization;
using System.Numerics;
using System.Text;

namespace Morfo.IO;

/// <summary>
/// The text <c>Print</c> and <c>Println</c> write for one element.
/// </summary>
internal static class ElementText
{
    /// <summary>
    /// The text of <paramref name="value"/>, the same under every culture:
    /// what <c>Writer</c> wrote, <c>Reader</c> reads, and it parses with the
    /// invariant culture. Left to <c>Console.WriteLine</c> a number took the
    /// machine's own decimal separator and minus sign.
    /// <para>
    /// A <c>double</c>, a <c>float</c> or a <c>Half</c> is the shortest
    /// decimal text that reads back as the same value, with no exponent:
    /// <c>1e15</c> is <c>1000000000000000</c>, not the <c>1E+15</c> of
    /// <c>ToString</c>. <c>NaN</c> and the infinities keep their invariant
    /// names. See docs/modules/io-output.md.
    /// </para>
    /// </summary>
    internal static string? Of<T>(T value) => value switch
    {
        int x => x.ToString(CultureInfo.InvariantCulture),
        long x => x.ToString(CultureInfo.InvariantCulture),
        double x => WithNoExponent(Shortest(x, "G17")),
        float x => WithNoExponent(Shortest(x, "G9")),
        Half x => WithNoExponent(Shortest(x, "G5")),
        IFormattable x => x.ToString(null, CultureInfo.InvariantCulture),
        _ => value?.ToString(),
    };

    /// <summary>
    /// Writes the text of <paramref name="value"/> into
    /// <paramref name="destination"/>, with no string made for it, when the
    /// value formats itself into a span and the text is what
    /// <see cref="Of"/> gives: any <c>ISpanFormattable</c> but the three
    /// floating-point types, whose text is not their own. False when it does
    /// not, or when the text does not fit.
    /// </summary>
    internal static bool TryFormat<T>(T value, Span<char> destination, out int written)
    {
        if (value is ISpanFormattable && value is not (double or float or Half))
            return ((ISpanFormattable)value).TryFormat(destination, out written, default, CultureInfo.InvariantCulture);

        written = 0;
        return false;
    }

    /// <summary>
    /// What <c>ToString</c> gives <paramref name="value"/>, which is its
    /// shortest text that reads back, but for a few powers of two. There the
    /// value below is nearer than the one above, and .NET 10 writes 2^-25 as
    /// <c>2.980232238769531E-08</c>: the <c>double</c> under it. Such a value
    /// takes <paramref name="everyDigit"/>, the format that always reads back.
    /// </summary>
    private static string Shortest<T>(T value, string everyDigit)
        where T : IBinaryFloatingPointIeee754<T>
    {
        string shortest = value.ToString(null, CultureInfo.InvariantCulture);
        if (T.IsPow2(T.Abs(value)) && T.Parse(shortest, CultureInfo.InvariantCulture) != value)
            shortest = value.ToString(everyDigit, CultureInfo.InvariantCulture);
        return shortest;
    }

    /// <summary>
    /// <paramref name="shortest"/> is what <c>ToString</c> gives a
    /// floating-point value under the invariant culture: its shortest digits,
    /// as <c>1.2345E-05</c> once the exponent is out of the range the type
    /// writes in full. The digits are kept and the point is moved, zeros
    /// filling the gap either way.
    /// </summary>
    private static string WithNoExponent(string shortest)
    {
        int e = shortest.IndexOf('E');
        if (e < 0)
            return shortest; // In full already, or NaN, Infinity, -Infinity.

        int start = shortest[0] == '-' ? 1 : 0;
        int point = shortest.IndexOf('.');
        int whole = (point < 0 ? e : point) - start;
        int exponent = int.Parse(shortest.AsSpan(e + 1), NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture);

        var digits = new StringBuilder(e - start);
        digits.Append(shortest, start, whole);
        if (point >= 0)
            digits.Append(shortest, point + 1, e - point - 1);

        // Where the point stands among the digits: before the first one when
        // it is zero or less, past the last one when it is their count or more.
        int position = whole + exponent;
        var text = new StringBuilder();
        text.Append(shortest, 0, start);
        if (position <= 0)
            text.Append("0.").Append('0', -position).Append(digits);
        else if (position >= digits.Length)
            text.Append(digits).Append('0', position - digits.Length);
        else
            text.Append(digits, 0, position).Append('.').Append(digits, position, digits.Length - position);
        return text.ToString();
    }
}
