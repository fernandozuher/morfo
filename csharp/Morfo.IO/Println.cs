using System.Buffers;

namespace Morfo.IO;

public static partial class Writer
{
    // How many characters pile up before a block is handed to Console.Out.
    private const int BlockSize = 1 << 16;

    // The room an element formatted in place is sure to find: the longest
    // Int128 takes 40 characters.
    private const int Room = 64;

    /// <summary>
    /// Prints each element of values on its own line.
    /// <para>
    /// Each one is written as <c>Print</c> writes it.
    /// </para>
    /// <para>
    /// The lines reach <c>Console.Out</c> a block at a time, not one by one:
    /// <c>Console.Out</c> flushes at every write, which is a system call a
    /// line. A block is written when it is full and before the call returns,
    /// or throws, so nothing stays pending past the call and a lazy sequence
    /// is never held whole. What the sequence itself prints while it is
    /// enumerated comes out before the block its elements are in.
    /// </para>
    /// </summary>
    /// <example><code>Writer.Println(new[] { 1, 2, 3 });</code></example>
    public static void Println<T>(IEnumerable<T> values)
    {
        // Through Console.Out, not around it: a Console.SetOut of the
        // caller's is where the lines go.
        TextWriter output = Console.Out;
        string newLine = output.NewLine;
        char[] block = ArrayPool<char>.Shared.Rent(BlockSize);
        int used = 0;
        try
        {
            foreach (var value in values)
            {
                if (block.Length - used < Room)
                    Drain(output, block, ref used);

                if (ElementText.TryFormat(value, block.AsSpan(used), out int written))
                    used += written;
                else
                    Append(output, block, ref used, ElementText.Of(value));
                Append(output, block, ref used, newLine);
            }
        }
        finally
        {
            try
            {
                Drain(output, block, ref used);
            }
            finally
            {
                ArrayPool<char>.Shared.Return(block);
            }
        }
    }

    // Writes what the block holds and empties it. Emptied first: a write
    // that throws is not tried again on the way out.
    private static void Drain(TextWriter output, char[] block, ref int used)
    {
        int count = used;
        used = 0;
        if (count > 0)
            output.Write(block, 0, count);
    }

    // Adds text to the block, writing the block out first when the text
    // does not fit, and the text by itself when no block could hold it.
    private static void Append(TextWriter output, char[] block, ref int used, string? text)
    {
        if (string.IsNullOrEmpty(text))
            return;

        if (text.Length > block.Length - used)
        {
            Drain(output, block, ref used);
            if (text.Length > block.Length)
            {
                output.Write(text);
                return;
            }
        }
        text.CopyTo(block.AsSpan(used));
        used += text.Length;
    }
}
