namespace Morfo.IO;

public static partial class Reader
{
    /// <summary>
    /// Reads and discards a full line, for input that must be consumed
    /// from stdin but isn't otherwise needed.
    /// </summary>
    /// <example><code>Reader.SkipInputLn();</code></example>
    public static void SkipInputLn()
        => Tokenizer.NextLine();
}
