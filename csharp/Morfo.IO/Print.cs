namespace Morfo.IO;

/// <summary>
/// Stdout writing: <c>Print</c> puts a whole sequence on one line,
/// <c>Println</c> puts each element on its own.
/// </summary>
public static partial class Writer
{
    /// <summary>
    /// Prints every element of values on one line, joined by sep.
    /// <para>
    /// A number is written the same under every culture, and a
    /// floating-point one with no exponent: the text <c>Reader</c> reads back.
    /// </para>
    /// </summary>
    /// <example><code>Writer.Print(new[] { 1, 2, 3 });</code></example>
    /// <example><code>Writer.Print(new[] { 1, 2, 3 }, ", ");</code></example>
    public static void Print<T>(IEnumerable<T> values, string sep = " ")
        => Console.WriteLine(string.Join(sep, values.Select(ElementText.Of)));
}
