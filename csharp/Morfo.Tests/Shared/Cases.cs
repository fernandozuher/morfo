using System.Collections;
using System.Globalization;
using System.Text;
using Xunit;

namespace Morfo.Tests.Shared;

/// One line of a shared case file; the format is in tests/shared/model.py.
public sealed class Row(string[] fields)
{
    public string[] Fields { get; } = fields;
    private string Field(int i) => Fields[3 + i];
    public int Int(int i) => int.Parse(Field(i), CultureInfo.InvariantCulture);
    public double Double(int i) => Cases.Number(Field(i));
    public int[] Ints(int i) => Cases.Split(Field(i)).Select(s => int.Parse(s, CultureInfo.InvariantCulture)).ToArray();
    public double[] Doubles(int i) => Cases.Split(Field(i)).Select(Cases.Number).ToArray();
    public string Str(int i) => Cases.Unescape(Field(i)[1..^1]);
    public string[] Strs(int i) => Cases.Split(Field(i)).Select(s => Cases.Unescape(s[1..^1])).ToArray();
    public int?[] NInts(int i) => Cases.Split(Field(i)).Select(s => s == "null" ? (int?)null : int.Parse(s, CultureInfo.InvariantCulture)).ToArray();
}

public static class Cases
{
    public static int Max(int a, int b) => a > b ? a : b;
    public static int CmpDesc(int a, int b) => b.CompareTo(a);
    public static bool Same(int a, int b) => a % 2 == b % 2;
    public static long[] Longs(int[] a) => Array.ConvertAll(a, x => (long)x);

    public static IEnumerable<string> Split(string field)
    {
        var inner = field[1..^1];
        return inner.Length == 0 ? [] : inner.Split(',');
    }

    public static string Unescape(string s)
    {
        var bytes = new List<byte>();
        for (var i = 0; i < s.Length;)
        {
            if (s[i] == '%')
            {
                bytes.Add(Convert.ToByte(s.Substring(i + 1, 2), 16));
                i += 3;
            }
            else
            {
                var rune = Rune.GetRuneAt(s, i);
                var buffer = new byte[4];
                bytes.AddRange(buffer[..rune.EncodeToUtf8(buffer)]);
                i += rune.Utf16SequenceLength;
            }
        }
        return Encoding.UTF8.GetString(bytes.ToArray());
    }

    public static double Number(string t) => t switch
    {
        "nan" => double.NaN,
        "inf" => double.PositiveInfinity,
        "-inf" => double.NegativeInfinity,
        _ => double.Parse(t, CultureInfo.InvariantCulture),
    };

    private static string Escape(string s)
    {
        var sb = new StringBuilder("\"");
        foreach (var ch in s)
        {
            if ("%\",[]{}:".Contains(ch) || ch < 0x20 || ch == 0x7F)
            {
                sb.Append('%').Append(((int)ch).ToString("X2", CultureInfo.InvariantCulture));
            }
            else
            {
                sb.Append(ch);
            }
        }
        return sb.Append('"').ToString();
    }

    public static string Render(object? v) => v switch
    {
        null => "null",
        bool b => b ? "true" : "false",
        int or long or uint or ulong or short or byte => Convert.ToString(v, CultureInfo.InvariantCulture)!,
        double d => "~" + d.ToString("R", CultureInfo.InvariantCulture),
        string s => Escape(s),
        IDictionary m => "{" + string.Join(",", m.Keys.Cast<object>().OrderBy(k => k).Select(k => Render(k) + ":" + Render(m[k]))) + "}",
        IEnumerable e => "[" + string.Join(",", e.Cast<object?>().Select(Render)) + "]",
        _ => throw new ArgumentException($"no canonical text for {v.GetType()}"),
    };

    private static bool Equal(string a, string b)
    {
        var x = Number(a);
        var y = Number(b);
        if (double.IsNaN(x) || double.IsNaN(y))
        {
            return double.IsNaN(x) && double.IsNaN(y);
        }
        return x.Equals(y) && double.IsNegative(x) == double.IsNegative(y);
    }

    private static List<string> Tokens(string s) =>
        s.TrimStart('~').Split(['[', ']', ','], StringSplitOptions.RemoveEmptyEntries).ToList();

    private static bool Matches(string actual, string expected)
    {
        if (!actual.Contains('~') && !expected.Contains('~'))
        {
            return actual == expected;
        }
        var a = Tokens(actual);
        var b = Tokens(expected);
        return a.Count == b.Count && a.Zip(b).All(p => Equal(p.First, p.Second));
    }

    private static string CasesDir()
    {
        for (var dir = new DirectoryInfo(AppContext.BaseDirectory); dir != null; dir = dir.Parent)
        {
            var candidate = Path.Combine(dir.FullName, "tests", "shared", "cases");
            if (Directory.Exists(candidate))
            {
                return candidate;
            }
        }
        throw new DirectoryNotFoundException("tests/shared/cases");
    }

    public static void Run(string name, Func<Row, string> fn)
    {
        var failures = new List<string>();
        foreach (var line in File.ReadLines(Path.Combine(CasesDir(), name + ".txt")))
        {
            if (line.Length == 0 || line[0] == '#')
            {
                continue;
            }
            var fields = line.Split('\t');
            if (fields[1] != "*" && !fields[1].Split(',').Contains("cs"))
            {
                continue;
            }
            var expected = fields[^1];
            string actual;
            try
            {
                actual = fn(new Row(fields));
            }
            catch (Exception e) when (e is not Xunit.Sdk.XunitException)
            {
                actual = expected == "!" ? "!" : "! " + e.GetType().Name + ": " + e.Message;
            }
            if (!Matches(actual, expected))
            {
                failures.Add($"case {fields[0]} concern \"{fields[2]}\": expected {expected}, got {actual}");
            }
        }
        Assert.True(failures.Count == 0, string.Join("\n", failures.Take(20)));
    }
}
