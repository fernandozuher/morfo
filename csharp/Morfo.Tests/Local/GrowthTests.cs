using System.Diagnostics;
using Morfo.Search;
using Xunit;

namespace Morfo.Tests.Local;

/// Needs real time or a lot of memory, so it is left out of the ordinary run:
/// dotnet run --project Morfo.Tests -p:MorfoLocal=true -- -class Morfo.Tests.Local.GrowthTests
public class GrowthTests
{
    [Fact]
    public void TheSpanBoundsDoNotOverflowTheirMidpointOnTheLongestArray()
    {
        // Zeroed and untouched but for the few probes, so most of this is never committed.
        var values = new byte[Array.MaxLength];
        Assert.Equal(values.Length, new ReadOnlySpan<byte>(values).LowerBound((byte)1));
        Assert.Equal(values.Length, new ReadOnlySpan<byte>(values).UpperBound((byte)0));
    }

    private static double SecondsToRead(int tokens)
    {
        string input = string.Join(' ', Enumerable.Repeat("12345", tokens)) + "\n";
        var clock = Stopwatch.StartNew();
        Assert.Equal([tokens.ToString()], Child.Lines(input, "len.ln.int"));
        return clock.Elapsed.TotalSeconds;
    }

    [Fact]
    public void ReadingGrowsLinearlyWithTheInput()
    {
        double small = SecondsToRead(1 << 20);
        double large = SecondsToRead(1 << 21);
        Assert.InRange(large / small, 0.5, 3.5);
    }
}
