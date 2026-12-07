using System.Collections;
using System.Diagnostics;
using System.Globalization;
using System.Text;
using Xunit;

namespace Morfo.Tests;

/// A sequence that can be walked once, counting what is asked of it.
public sealed class Once<T>(IEnumerable<T> items) : IEnumerable<T>
{
    public int Enumerations { get; private set; }
    public int MoveNexts { get; private set; }
    public int Yielded { get; private set; }
    public int Disposes { get; private set; }

    public IEnumerator<T> GetEnumerator()
    {
        if (++Enumerations > 1)
        {
            throw new InvalidOperationException("walked twice");
        }
        return new Walker(this, items.GetEnumerator());
    }

    IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();

    private sealed class Walker(Once<T> owner, IEnumerator<T> inner) : IEnumerator<T>
    {
        public T Current => inner.Current;
        object? IEnumerator.Current => Current;

        public bool MoveNext()
        {
            owner.MoveNexts++;
            bool moved = inner.MoveNext();
            if (moved)
            {
                owner.Yielded++;
            }
            return moved;
        }

        public void Reset() => throw new NotSupportedException();

        public void Dispose()
        {
            owner.Disposes++;
            inner.Dispose();
        }
    }
}

public static class Sources
{
    public static Once<T> Once<T>(params T[] items) => new(items);

    /// 0, 1, 2, .. without end.
    public static IEnumerable<int> Naturals()
    {
        for (int i = 0; ; i++)
        {
            yield return i;
        }
    }

    /// Every array of up to `maxLength` elements over the given values, the empty one included.
    public static IEnumerable<int[]> AllArrays(int maxLength, params int[] over)
    {
        IEnumerable<int[]> level = [[]];
        for (int length = 0; length <= maxLength; length++)
        {
            foreach (int[] array in level)
            {
                yield return array;
            }
            level = level.SelectMany(a => over.Select(x => a.Append(x).ToArray())).ToList();
        }
    }
}

public sealed class Tally
{
    public long Compares { get; set; }
    public long Hashes { get; set; }
}

/// An element that counts its comparisons in a tally; `Tag` tells equal ones apart.
public sealed class Counted(int value, Tally tally, int tag = 0) : IComparable<Counted>, IEquatable<Counted>
{
    public int Value { get; } = value;
    public int Tag { get; } = tag;

    public int CompareTo(Counted? other)
    {
        tally.Compares++;
        return Value.CompareTo(other!.Value);
    }

    public bool Equals(Counted? other) => other is not null && Value == other.Value;
    public override bool Equals(object? obj) => Equals(obj as Counted);

    public override int GetHashCode()
    {
        tally.Hashes++;
        return Value;
    }

    public override string ToString() => $"{Value}#{Tag}";
}

/// A list over an array, counting reads and writes.
public sealed class CountingList<T>(T[] items) : IList<T>, IReadOnlyList<T>
{
    public long Reads { get; private set; }
    public long Writes { get; private set; }
    public T[] Items { get; } = items;

    public T this[int index]
    {
        get
        {
            Reads++;
            return Items[index];
        }
        set
        {
            Writes++;
            Items[index] = value;
        }
    }

    public int Count => Items.Length;
    public bool IsReadOnly => false;
    public void Add(T item) => throw new NotSupportedException();
    public void Clear() => throw new NotSupportedException();
    public bool Contains(T item) => throw new NotSupportedException();
    public void CopyTo(T[] array, int arrayIndex) => throw new NotSupportedException();
    public IEnumerator<T> GetEnumerator() => throw new NotSupportedException();
    IEnumerator IEnumerable.GetEnumerator() => throw new NotSupportedException();
    public int IndexOf(T item) => throw new NotSupportedException();
    public void Insert(int index, T item) => throw new NotSupportedException();
    public bool Remove(T item) => throw new NotSupportedException();
    public void RemoveAt(int index) => throw new NotSupportedException();
}

/// The list 0, 1, .. size - 1, stored nowhere: a list longer than memory could hold.
public sealed class VirtualList(int size) : IList<int>
{
    public long Reads { get; private set; }

    public int this[int index]
    {
        get
        {
            Assert.InRange(index, 0, size - 1);
            Reads++;
            return index;
        }
        set => throw new NotSupportedException();
    }

    public int Count => size;
    public bool IsReadOnly => true;
    public void Add(int item) => throw new NotSupportedException();
    public void Clear() => throw new NotSupportedException();
    public bool Contains(int item) => throw new NotSupportedException();
    public void CopyTo(int[] array, int arrayIndex) => throw new NotSupportedException();
    public IEnumerator<int> GetEnumerator() => throw new NotSupportedException();
    IEnumerator IEnumerable.GetEnumerator() => throw new NotSupportedException();
    public int IndexOf(int item) => throw new NotSupportedException();
    public void Insert(int index, int item) => throw new NotSupportedException();
    public bool Remove(int item) => throw new NotSupportedException();
    public void RemoveAt(int index) => throw new NotSupportedException();
}

public static class Alloc
{
    /// The bytes one call allocates on this thread: the first two calls pay for JIT and statics,
    /// and the least of several later ones is taken, since noise only ever adds.
    public static long Bytes(Action action)
    {
        action();
        action();
        long best = long.MaxValue;
        for (int i = 0; i < 8 && best > 0; i++)
        {
            long before = GC.GetAllocatedBytesForCurrentThread();
            action();
            best = System.Math.Min(best, GC.GetAllocatedBytesForCurrentThread() - before);
        }
        return best;
    }
}

/// Runs code with a culture set, and puts the old one back.
public sealed class CultureScope : IDisposable
{
    private readonly CultureInfo saved = CultureInfo.CurrentCulture;

    public CultureScope(string name) => CultureInfo.CurrentCulture = Cultures.Named(name);

    public void Dispose() => CultureInfo.CurrentCulture = saved;
}

/// Launches Morfo.Tests.Child: text on its stdin, a list of operations on its command line.
public static class Child
{
    private static readonly string Dll = Locate();

    private static string Locate()
    {
        // bin/<configuration>/<framework>, in the sibling project.
        var framework = new DirectoryInfo(AppContext.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar));
        var configuration = framework.Parent!;
        var csharp = configuration.Parent!.Parent!.Parent!;
        return Path.Combine(csharp.FullName, "Morfo.Tests.Child", "bin", configuration.Name, framework.Name, "Morfo.Tests.Child.dll");
    }

    /// The child's stdout as lines, without the empty piece after the last line break.
    public static string[] Lines(string stdin, params string[] ops)
    {
        string output = Output(stdin, ops);
        string[] lines = output.Split('\n');
        return lines[^1].Length == 0 ? lines[..^1] : lines;
    }

    /// The child's stdout, byte for byte, decoded as UTF-8.
    public static string Output(string stdin, params string[] ops) => Run([stdin], TimeSpan.Zero, ops);

    /// Delivers each chunk separately, with a pause so that the child has read it before the next.
    public static string[] LinesInChunks(string[] chunks, TimeSpan pause, params string[] ops) =>
        Run(chunks, pause, ops).Split('\n', StringSplitOptions.RemoveEmptyEntries);

    private static string Run(string[] chunks, TimeSpan pause, string[] ops)
    {
        var start = new ProcessStartInfo("dotnet")
        {
            RedirectStandardInput = true,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            UseShellExecute = false,
            StandardInputEncoding = new UTF8Encoding(false),
            StandardOutputEncoding = new UTF8Encoding(false),
        };
        start.ArgumentList.Add(Dll);
        foreach (string op in ops)
        {
            start.ArgumentList.Add(op);
        }
        start.Environment["LANG"] = "en_US.UTF-8";
        start.Environment.Remove("LC_ALL");

        using Process process = Process.Start(start)!;
        Task<string> output = process.StandardOutput.ReadToEndAsync();
        Task<string> errors = process.StandardError.ReadToEndAsync();

        // A reader that fails stops reading, and the pipe then breaks under a large write.
        try
        {
            for (int i = 0; i < chunks.Length; i++)
            {
                if (i > 0)
                {
                    Thread.Sleep(pause);
                }
                process.StandardInput.Write(chunks[i]);
                process.StandardInput.Flush();
            }
            process.StandardInput.Close();
        }
        catch (IOException)
        {
        }

        // Against a hung child only: no test depends on how fast this is.
        if (!process.WaitForExit(120_000))
        {
            process.Kill();
            Assert.Fail("the child did not finish");
        }

        string text = output.GetAwaiter().GetResult();
        string error = errors.GetAwaiter().GetResult();
        Assert.True(process.ExitCode == 0, $"child exited {process.ExitCode}: {error}");
        return text;
    }
}
