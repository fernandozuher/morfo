namespace Morfo.IO;

public static partial class Reader
{
    /// <summary>
    /// Reads and discards a single whitespace-delimited token, for input
    /// that must be consumed from stdin but isn't otherwise needed.
    /// </summary>
    /// <example><code>Reader.SkipInput();</code></example>
    public static void SkipInput()
        => Tokenizer.NextToken();

    /// <summary>
    /// Reads and discards exactly n whitespace-delimited tokens. Tokens
    /// may span multiple lines.
    /// </summary>
    /// <example><code>Reader.SkipInput(3);</code></example>
    public static void SkipInput(int n)
    {
        for (var i = 0; i < n; i++)
            Tokenizer.NextToken();
    }
}
