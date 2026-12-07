using Morfo.Search;
using Xunit;

namespace Morfo.Tests;

public class SearchTests
{
    private static int LowerByScan(int[] values, int x) => values.TakeWhile(v => v < x).Count();
    private static int UpperByScan(int[] values, int x) => values.TakeWhile(v => v <= x).Count();

    private static IEnumerable<int[]> SortedArrays() =>
        Sources.AllArrays(6, 0, 1, 2).Where(a => a.Zip(a.Skip(1)).All(p => p.First <= p.Second));

    [Fact]
    public void BothFormsOfLowerBoundAgreeWithAScanOnEverySmallSortedArray()
    {
        foreach (int[] values in SortedArrays())
        {
            for (int x = -1; x <= 3; x++)
            {
                int expected = LowerByScan(values, x);
                Assert.Equal(expected, ((IList<int>)values).LowerBound(x));
                Assert.Equal(expected, new ReadOnlySpan<int>(values).LowerBound(x));
            }
        }
    }

    [Fact]
    public void BothFormsOfUpperBoundAgreeWithAScanOnEverySmallSortedArray()
    {
        foreach (int[] values in SortedArrays())
        {
            for (int x = -1; x <= 3; x++)
            {
                int expected = UpperByScan(values, x);
                Assert.Equal(expected, ((IList<int>)values).UpperBound(x));
                Assert.Equal(expected, new ReadOnlySpan<int>(values).UpperBound(x));
            }
        }
    }

    [Fact]
    public void AnArrayOrAListReachesTheBoundsWithoutACast()
    {
        int[] array = [1, 3, 3, 5];
        var list = new List<int>(array);
        Assert.Equal(1, array.LowerBound(3));
        Assert.Equal(3, array.UpperBound(3));
        Assert.Equal(1, list.LowerBound(3));
        Assert.Equal(3, list.UpperBound(3));
    }

    [Fact]
    public void EmptyInputGivesZeroFromBothFormsOfBoth()
    {
        Assert.Equal(0, ((IList<int>)Array.Empty<int>()).LowerBound(7));
        Assert.Equal(0, ((IList<int>)Array.Empty<int>()).UpperBound(7));
        Assert.Equal(0, ReadOnlySpan<int>.Empty.LowerBound(7));
        Assert.Equal(0, ReadOnlySpan<int>.Empty.UpperBound(7));
    }

    [Fact]
    public void AValueAboveEveryElementGivesTheLength()
    {
        int[] values = [1, 2, 3];
        Assert.Equal(3, ((IList<int>)values).LowerBound(4));
        Assert.Equal(3, ((IList<int>)values).UpperBound(4));
        Assert.Equal(3, new ReadOnlySpan<int>(values).LowerBound(4));
        Assert.Equal(3, new ReadOnlySpan<int>(values).UpperBound(4));
    }

    [Fact]
    public void TheHalfOpenRangeIsTheRunOfEquals()
    {
        int[] values = [1, 2, 2, 2, 3];
        Assert.Equal(3, values.UpperBound(2) - values.LowerBound(2));
        Assert.Equal(0, values.UpperBound(9) - values.LowerBound(9));
    }

    [Fact]
    public void TheBoundsWorkOnEveryElementTypeThatCompares()
    {
        string[] words = ["apple", "fig", "fig", "kiwi"];
        Assert.Equal(1, ((IList<string>)words).LowerBound("fig"));
        Assert.Equal(3, ((IList<string>)words).UpperBound("fig"));
        Assert.Equal(1, new ReadOnlySpan<string>(words).LowerBound("fig"));
        Assert.Equal(3, new ReadOnlySpan<string>(words).UpperBound("fig"));

        long[] longs = [long.MinValue, 0, long.MaxValue];
        Assert.Equal(2, ((IList<long>)longs).LowerBound(long.MaxValue));
        Assert.Equal(3, ((IList<long>)longs).UpperBound(long.MaxValue));

        double[] doubles = [-0.5, 0.5, 0.5, 1.5];
        Assert.Equal(1, new ReadOnlySpan<double>(doubles).LowerBound(0.5));
        Assert.Equal(3, new ReadOnlySpan<double>(doubles).UpperBound(0.5));

        // CompareTo is -1 for NaN against any number: NaN sorts first.
        double[] withNaN = [double.NaN, 1.0, 2.0];
        Assert.Equal(1, ((IList<double>)withNaN).LowerBound(1.0));
        Assert.Equal(0, ((IList<double>)withNaN).LowerBound(double.NaN));
        Assert.Equal(1, ((IList<double>)withNaN).UpperBound(double.NaN));
    }

    [Fact]
    public void AnUnsortedSequenceGivesAnIndexInRangeAndNeverACrash()
    {
        foreach (int[] values in Sources.AllArrays(6, 0, 1, 2))
        {
            for (int x = -1; x <= 3; x++)
            {
                Assert.InRange(((IList<int>)values).LowerBound(x), 0, values.Length);
                Assert.InRange(((IList<int>)values).UpperBound(x), 0, values.Length);
                Assert.InRange(new ReadOnlySpan<int>(values).LowerBound(x), 0, values.Length);
                Assert.InRange(new ReadOnlySpan<int>(values).UpperBound(x), 0, values.Length);
            }
        }
    }

    [Fact]
    public void ANullListThrowsArgumentNull()
    {
        Assert.Throws<ArgumentNullException>(() => ((IList<int>)null!).LowerBound(1));
        Assert.Throws<ArgumentNullException>(() => ((IList<int>)null!).UpperBound(1));
    }

    [Fact]
    public void TheInputIsNotWrittenTo()
    {
        var list = new CountingList<int>([1, 2, 3]);
        list.LowerBound(2);
        list.UpperBound(2);
        Assert.Equal(0, list.Writes);
    }

    [Fact]
    public void TheMidpointDoesNotOverflowOnAListNearTheLimitOfAnInt()
    {
        var list = new VirtualList(int.MaxValue);
        Assert.Equal(int.MaxValue - 1, list.LowerBound(int.MaxValue - 1));
        Assert.Equal(int.MaxValue, list.UpperBound(int.MaxValue - 1));
        Assert.Equal(int.MaxValue, list.LowerBound(int.MaxValue));
        Assert.Equal(1, list.UpperBound(0));
    }
}
