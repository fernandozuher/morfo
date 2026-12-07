using System.Runtime.CompilerServices;

namespace Morfo.IO;

/// <summary>
/// Shared stdin tokenizer used by every read function in this library.
/// Mirrors C++'s operator>> stream semantics: whitespace (spaces, tabs,
/// newlines) is just a delimiter, not a line boundary.
/// </summary>
/// <remarks>
/// One line is read at a time, with <c>Console.In.ReadLine()</c>, and its
/// tokens are cut out of it: <c>Console.In</c> is a synchronized reader, and
/// asking it for one character at a time takes its lock twice a character.
/// A terminal hands its input over a line at a time too, so an interactive
/// run is held no longer than one that reads by the character. What is left
/// of a line after a token is the tokenizer's: a <c>Console.ReadLine()</c>
/// of the caller's own gets the line after it. Whitespace is what
/// <c>char.IsWhiteSpace</c> says it is.
/// </remarks>
internal static class Tokenizer
{
    private static readonly TextReader Input = Console.In;

    // One read at a time, as Console.In itself allows only one: two threads
    // reading tokens each get whole ones.
    private static readonly Lock Gate = new();

    // The line in hand, and how far into it the reads have gone.
    private static string _line = "";
    private static int _position;

    /// <summary>
    /// Reads the next whitespace-delimited token, skipping any leading
    /// whitespace (including newlines) first. The token is handed out where
    /// it lies in its line: no string is made for it.
    /// </summary>
    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    public static ReadOnlySpan<char> NextToken()
    {
        lock (Gate)
        {
            SeekToken("a token");
            return TokenAt(_line, ref _position);
        }
    }

    /// <summary>
    /// Reads what is left of the line in hand, or the next line that is not
    /// blank when nothing is (mirrors C++'s <c>is &gt;&gt; std::ws</c> before
    /// getline). The whitespace before its first token is not part of it.
    /// </summary>
    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    public static string NextLine()
    {
        lock (Gate)
        {
            SeekToken("a line");
            string rest = _position == 0 ? _line : _line.Substring(_position);
            _position = _line.Length;
            return rest;
        }
    }

    /// <summary>
    /// The token of <paramref name="line"/> at or after
    /// <paramref name="position"/>, which is left just past it. Empty when
    /// the line holds no more.
    /// </summary>
    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    public static ReadOnlySpan<char> TokenAt(string line, ref int position)
    {
        int start = position;
        while (start < line.Length && char.IsWhiteSpace(line[start]))
            start++;
        int end = start;
        while (end < line.Length && !char.IsWhiteSpace(line[end]))
            end++;
        position = end;
        return line.AsSpan(start, end - start);
    }

    /// <summary>How many tokens <paramref name="line"/> holds.</summary>
    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    public static int CountTokens(string line)
    {
        int count = 0;
        int position = 0;
        while (!TokenAt(line, ref position).IsEmpty)
            count++;
        return count;
    }

    // Leaves the cursor on the first character of the next token, taking
    // further lines as they are needed.
    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    private static void SeekToken(string what)
    {
        string line = _line;
        int start = _position;
        while (true)
        {
            while (start < line.Length && char.IsWhiteSpace(line[start]))
                start++;
            if (start < line.Length)
                break;

            // Left empty at the end of input, so the next read asks again.
            _line = "";
            _position = 0;
            line = Input.ReadLine() ?? throw new EndOfStreamException($"morfo: end of input while reading {what}");
            _line = line;
            start = 0;
        }
        _position = start;
    }
}
