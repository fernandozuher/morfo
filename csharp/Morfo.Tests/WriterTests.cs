using System.Globalization;
using Xunit;

namespace Morfo.Tests;

/// Writer through captured stdout. Each test is one child: the output is compared byte for byte.
public class WriterTests
{
    private static string Output(params string[] ops) => Child.Output("", ["culture:invariant", .. ops]);

    [Fact]
    public void PrintPutsEverythingOnOneLineJoinedByASpace() =>
        Assert.Equal("1 2 3\n", Output("p.ints"));

    [Fact]
    public void PrintTakesAnySeparator()
    {
        Assert.Equal("1, 2, 3\n", Output("p.sep:, "));
        Assert.Equal("123\n", Output("p.sep:"));
        Assert.Equal("1\n2\n3\n", Output("p.sep:\n"));
    }

    [Fact]
    public void PrintOfNothingIsAnEmptyLine() =>
        Assert.Equal("\n", Output("p.empty"));

    [Fact]
    public void PrintOverEachElementType()
    {
        string output = Output("p.strings", "p.nulls", "p.doubles", "p.negative", "p.bools");
        Assert.Equal("a b c é😀\na  b\n1.5 -0.25 1234567.5\n-5 1234567\nTrue False\n", output);
    }

    [Fact]
    public void PrintJoinsFirstAndThenWritesOnce()
    {
        // The whole sequence is read before anything is written.
        Assert.Equal("(made 1)\n(made 2)\n1 2\n", Output("p.lazy"));
        // So a source that fails leaves nothing behind.
        Assert.Equal("!InvalidOperationException\n", Output("p.failing"));
    }

    [Fact]
    public void PrintlnPutsEachElementOnItsOwnLine() =>
        Assert.Equal("1\n2\n3\n", Output("l.ints"));

    [Fact]
    public void PrintlnOfNothingWritesNothing() =>
        Assert.Equal("", Output("l.empty"));

    [Fact]
    public void PrintlnOverEachElementType()
    {
        string output = Output("l.strings", "l.nulls", "l.doubles", "l.negative", "l.bools");
        Assert.Equal("a\nb c\né😀\na\n\nb\n1.5\n-0.25\n1234567.5\n-5\n1234567\nTrue\nFalse\n", output);
    }

    [Fact]
    public void PrintlnWritesWhatItHasWhenTheSequenceFails()
    {
        // What the sequence prints itself comes out as it is made, ahead of the block its
        // elements wait in.
        Assert.Equal("(made 1)\n(made 2)\n1\n2\n", Output("l.lazy"));
        // Nothing stays in the block past the call, however the call ends.
        Assert.Equal("1\n2\n!InvalidOperationException\n", Output("l.failing"));
    }

    // Console.Out flushes at every write, a system call each: a WriteLine an element was a
    // hundred thousand of them here. The lines are handed over by the block, through whatever
    // Console.Out is at the time, and a block leaves before a lazy sequence has ended.
    [Fact]
    public void PrintlnHandsItsLinesOverByTheBlock()
    {
        const int n = 100_000;
        string[] lines = Output("l.writes:" + n).Split('\n');
        Assert.Equal(n + 2, lines.Length);
        Assert.Equal(Enumerable.Range(0, n).Select(i => i.ToString(CultureInfo.InvariantCulture)), lines.Take(n));

        long[] counts = [.. lines[n].Split(' ').Select(part => long.Parse(part[(part.IndexOf('=') + 1)..], CultureInfo.InvariantCulture))];
        long writes = counts[0], early = counts[1];
        // 588 890 characters, in blocks of 64 KiB.
        Assert.InRange(writes, 2, 50);
        Assert.InRange(early, 1, writes);
    }

    // The culture decides nothing: what Writer wrote, Reader reads, on any machine. Left to
    // Console.WriteLine a double took the machine's decimal comma under pt-BR, and an int the
    // U+2212 minus of sv-SE.
    [Fact]
    public void WriterWritesTheSameTextUnderEveryCulture()
    {
        string expected = "1.5 -0.25 1234567.5\n1.5\n-0.25\n1234567.5\n-5 1234567\n-5\n1234567\n";
        Assert.Equal(expected, Output("p.doubles", "l.doubles", "p.negative", "l.negative"));
        Assert.Equal(expected, Child.Output("", "culture:pt-BR", "p.doubles", "l.doubles", "culture:sv-SE", "p.negative", "l.negative"));
        Assert.Equal(expected, Child.Output("", "culture:sv-SE", "p.doubles", "l.doubles", "culture:pt-BR", "p.negative", "l.negative"));

        string mixed = "10000000000000000 25000000000 -5  x 1234567.25 -7\n";
        Assert.Equal(mixed, Output("p.mixed"));
        Assert.Equal(mixed, Child.Output("", "culture:sv-SE", "p.mixed"));
        Assert.Equal("10000000000000000\n25000000000\n-5\n\nx\n1234567.25\n-7\n", Child.Output("", "culture:pt-BR", "l.mixed"));
    }

    // "A floating-point element reads back": the shortest decimal text that reads back as the same
    // value, with no exponent. double.ToString turns to "1E+15" at 10^15 and to "1E-05" under 10^-4.
    [Fact]
    public void ADoubleIsWrittenWithNoExponent()
    {
        Assert.Equal("1234567 123456789.125 0.1 0.30000000000000004 0.3333333333333333 2 -3 -0\n", Output("p.floating"));
        Assert.Equal("1234567\n123456789.125\n0.1\n0.30000000000000004\n0.3333333333333333\n2\n-3\n-0\n", Output("l.floating"));
        Assert.Equal(
            "1000000000000000, 1000000000000000000000, 0.00001, 0.0000001, 0.00000000012, -250000000000000000000\n",
            Output("p.exponents"));
        Assert.Equal(
            "1000000000000000\n1000000000000000000000\n0.00001\n0.0000001\n0.00000000012\n-250000000000000000000\n",
            Output("l.exponents"));
        Assert.Equal("0." + new string('0', 323) + "5\n", Output("p.least"));
    }

    // The digits that tell the value from its neighbours, then zeros: what Rust and Go write. C and
    // C++ write the value's own digits there.
    [Fact]
    public void ADoublePastTwoToThe53IsPaddedWithZeros() =>
        Assert.Equal(
            "100000000000000000000000 123456789012345680000 17976931348623157" + new string('0', 292) + "\n",
            Output("p.past53"));

    [Fact]
    public void AFloatIsWrittenAsAFloat()
    {
        string[] expected =
        [
            "0.1", "16777216", "0.000025", "100000000", "34028235" + new string('0', 31), "0." + new string('0', 44) + "1",
        ];
        Assert.Equal(string.Join(' ', expected) + "\n", Output("p.floats"));
        Assert.Equal(string.Join('\n', expected) + "\n", Output("l.floats"));
    }

    [Fact]
    public void NaNAndTheInfinitiesKeepTheirInvariantNames()
    {
        Assert.Equal("NaN Infinity -Infinity\n", Output("p.notdigits"));
        Assert.Equal("NaN Infinity -Infinity\nNaN\nInfinity\n-Infinity\n", Child.Output("", "culture:sv-SE", "p.notdigits", "l.notdigits"));
    }

    [Fact]
    public void EveryDoubleFloatAndHalfReadsBackWithNoExponent()
    {
        const int Count = 20_000;
        var random = new Random(20261205);
        var doubles = new long[Count];
        var floats = new int[Count];
        for (int i = 0; i < Count; i++)
        {
            // Every power of two first: there the gap below is half the gap above.
            do
            {
                doubles[i] = i < 2098 ? BitConverter.DoubleToInt64Bits(double.ScaleB(1.0, i - 1074)) : random.NextInt64(long.MinValue, long.MaxValue);
            }
            while (!double.IsFinite(BitConverter.Int64BitsToDouble(doubles[i])));
            do
            {
                floats[i] = i < 277 ? BitConverter.SingleToInt32Bits(float.ScaleB(1.0f, i - 149)) : random.Next(int.MinValue, int.MaxValue);
            }
            while (!float.IsFinite(BitConverter.Int32BitsToSingle(floats[i])));
        }
        short[] halves = [.. Enumerable.Range(short.MinValue, 1 << 16).Select(i => (short)i).Where(i => Half.IsFinite(BitConverter.Int16BitsToHalf(i)))];

        string[] lines = Child.Lines(string.Join(' ', doubles), "culture:pt-BR", "l.bits64:" + Count);
        Assert.Equal(Count, lines.Length);
        Assert.All(lines.Zip(doubles), pair =>
        {
            Assert.Matches("^-?[0-9]+(\\.[0-9]+)?$", pair.First);
            Assert.Equal(pair.Second, BitConverter.DoubleToInt64Bits(double.Parse(pair.First, CultureInfo.InvariantCulture)));
        });

        lines = Child.Lines(string.Join(' ', floats), "culture:pt-BR", "l.bits32:" + Count);
        Assert.Equal(Count, lines.Length);
        Assert.All(lines.Zip(floats), pair =>
        {
            Assert.Matches("^-?[0-9]+(\\.[0-9]+)?$", pair.First);
            Assert.Equal(pair.Second, BitConverter.SingleToInt32Bits(float.Parse(pair.First, CultureInfo.InvariantCulture)));
        });

        lines = Child.Lines(string.Join(' ', halves), "culture:pt-BR", "l.bits16:" + halves.Length);
        Assert.Equal(halves.Length, lines.Length);
        Assert.All(lines.Zip(halves), pair =>
        {
            Assert.Matches("^-?[0-9]+(\\.[0-9]+)?$", pair.First);
            Assert.Equal(pair.Second, BitConverter.HalfToInt16Bits(Half.Parse(pair.First, CultureInfo.InvariantCulture)));
        });
    }
}
