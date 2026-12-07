namespace Morfo.IO;

/// <summary>
/// Token-based stdin reading: <c>Read</c>, <c>ReadLn</c>, <c>SkipInput</c>
/// and <c>SkipInputLn</c>. Every method draws from the same cursor over
/// <c>Console.In</c>, so reads compose in the order they are written.
/// </summary>
public static partial class Reader
{
    // The most elements Read(n) reserves before it has read one. A count comes
    // from the input, so a huge one with nothing behind it must end as an end
    // of input and not as an allocation failure; the array simply grows past
    // this when the tokens are there.
    private const int MaxReserve = 1 << 16;

    /// <summary>
    /// Reads a single whitespace-delimited token as T. Stream semantics:
    /// consumes exactly one token and leaves the rest of the line
    /// untouched for the next read call.
    /// </summary>
    /// <example><code>int n = Reader.Read&lt;int&gt;();</code></example>
    public static T Read<T>() where T : IParsable<T>
        => NumberToken<T>.Parse(Tokenizer.NextToken());

    /// <summary>
    /// Reads exactly n whitespace-delimited values of type T into an
    /// array. Tokens may span multiple lines.
    /// </summary>
    /// <example><code>int[] vec = Reader.Read&lt;int&gt;(5);</code></example>
    public static T[] Read<T>(int n) where T : IParsable<T>
    {
        var result = new T[System.Math.Min(n, MaxReserve)];
        for (var i = 0; i < n; i++)
        {
            if (i == result.Length)
                Array.Resize(ref result, (int)System.Math.Min(2L * result.Length, n));
            result[i] = NumberToken<T>.Parse(Tokenizer.NextToken());
        }
        return result;
    }

    /// <summary>
    /// Reads exactly n whitespace-delimited values of type T into any
    /// collection TCollection that supports a parameterless constructor
    /// and .Add (e.g. List&lt;T&gt;, HashSet&lt;T&gt;).
    /// </summary>
    /// <example><code>
    /// var vec = Reader.Read&lt;int, List&lt;int&gt;&gt;(5);
    /// var set = Reader.Read&lt;string, HashSet&lt;string&gt;&gt;(3);
    /// </code></example>
    public static TCollection Read<T, TCollection>(int n)
        where T : IParsable<T>
        where TCollection : ICollection<T>, new()
    {
        var collection = new TCollection();
        for (var i = 0; i < n; i++)
            collection.Add(NumberToken<T>.Parse(Tokenizer.NextToken()));
        return collection;
    }

    /// <summary>
    /// Reads consecutive whitespace-delimited tokens, one per type
    /// argument, as a destructurable tuple — the morfo spelling of one
    /// scanf line. Tuple elements evaluate left to right, so the reads
    /// happen in declaration order. Overloads cover 2 through 8 values.
    /// </summary>
    /// <example><code>
    /// var (x1, v1, x2, v2) = Reader.Read&lt;int, int, int, int&gt;();
    /// </code></example>
    public static (T1, T2) Read<T1, T2>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        => (Read<T1>(), Read<T2>());

    /// <inheritdoc cref="Read{T1, T2}()"/>
    public static (T1, T2, T3) Read<T1, T2, T3>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        where T3 : IParsable<T3>
        => (Read<T1>(), Read<T2>(), Read<T3>());

    /// <inheritdoc cref="Read{T1, T2}()"/>
    public static (T1, T2, T3, T4) Read<T1, T2, T3, T4>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        where T3 : IParsable<T3>
        where T4 : IParsable<T4>
        => (Read<T1>(), Read<T2>(), Read<T3>(), Read<T4>());

    /// <inheritdoc cref="Read{T1, T2}()"/>
    public static (T1, T2, T3, T4, T5) Read<T1, T2, T3, T4, T5>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        where T3 : IParsable<T3>
        where T4 : IParsable<T4>
        where T5 : IParsable<T5>
        => (Read<T1>(), Read<T2>(), Read<T3>(), Read<T4>(), Read<T5>());

    /// <inheritdoc cref="Read{T1, T2}()"/>
    public static (T1, T2, T3, T4, T5, T6) Read<T1, T2, T3, T4, T5, T6>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        where T3 : IParsable<T3>
        where T4 : IParsable<T4>
        where T5 : IParsable<T5>
        where T6 : IParsable<T6>
        => (Read<T1>(), Read<T2>(), Read<T3>(), Read<T4>(), Read<T5>(), Read<T6>());

    /// <inheritdoc cref="Read{T1, T2}()"/>
    public static (T1, T2, T3, T4, T5, T6, T7) Read<T1, T2, T3, T4, T5, T6, T7>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        where T3 : IParsable<T3>
        where T4 : IParsable<T4>
        where T5 : IParsable<T5>
        where T6 : IParsable<T6>
        where T7 : IParsable<T7>
        => (Read<T1>(), Read<T2>(), Read<T3>(), Read<T4>(), Read<T5>(), Read<T6>(), Read<T7>());

    /// <inheritdoc cref="Read{T1, T2}()"/>
    public static (T1, T2, T3, T4, T5, T6, T7, T8) Read<T1, T2, T3, T4, T5, T6, T7, T8>()
        where T1 : IParsable<T1>
        where T2 : IParsable<T2>
        where T3 : IParsable<T3>
        where T4 : IParsable<T4>
        where T5 : IParsable<T5>
        where T6 : IParsable<T6>
        where T7 : IParsable<T7>
        where T8 : IParsable<T8>
        => (Read<T1>(), Read<T2>(), Read<T3>(), Read<T4>(), Read<T5>(), Read<T6>(), Read<T7>(), Read<T8>());
}
