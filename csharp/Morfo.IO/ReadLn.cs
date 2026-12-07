namespace Morfo.IO;

public static partial class Reader
{
    /// <summary>
    /// Reads a full line and splits it on whitespace into a
    /// <typeparamref name="T"/> array.
    /// </summary>
    /// <example><code>int[] arr = Reader.ReadLn&lt;int&gt;();</code></example>
    public static T[] ReadLn<T>() where T : IParsable<T>
    {
        string line = Tokenizer.NextLine();

        // Counted first, so the array is made once, at its size.
        var result = new T[Tokenizer.CountTokens(line)];
        int position = 0;
        for (var i = 0; i < result.Length; i++)
            result[i] = NumberToken<T>.Parse(Tokenizer.TokenAt(line, ref position));
        return result;
    }

    /// <summary>
    /// Reads a full line and splits it on whitespace into any collection
    /// TCollection that supports a parameterless constructor and .Add
    /// (e.g. List&lt;T&gt;, HashSet&lt;T&gt;).
    /// </summary>
    /// <example><code>
    /// var vec = Reader.ReadLn&lt;int, List&lt;int&gt;&gt;();
    /// var set = Reader.ReadLn&lt;string, HashSet&lt;string&gt;&gt;();
    /// </code></example>
    public static TCollection ReadLn<T, TCollection>()
        where T : IParsable<T>
        where TCollection : ICollection<T>, new()
    {
        string line = Tokenizer.NextLine();

        var collection = new TCollection();
        int position = 0;
        while (Tokenizer.TokenAt(line, ref position) is { IsEmpty: false } token)
            collection.Add(NumberToken<T>.Parse(token));
        return collection;
    }
}
