using Morfo.Collections;
using Xunit;

namespace Morfo.Tests;

public class CollectionsTests
{
    private sealed record Box(int V);

    private sealed record Tagged(int Key, string Tag) : IComparable<Tagged>
    {
        public int CompareTo(Tagged? other) => Key.CompareTo(other!.Key);
    }

    // ------------------------------------------------------------ IsSorted

    [Fact]
    public void AnEmptyOrSingleElementSequenceIsSorted()
    {
        Assert.True(Array.Empty<int>().IsSorted());
        Assert.True(new[] { 1 }.IsSorted());
        Assert.True(Array.Empty<int>().IsSorted((_, _) => throw new InvalidOperationException()));
        Assert.True(new[] { 1 }.IsSorted((_, _) => throw new InvalidOperationException()));
    }

    [Fact]
    public void IsSortedAgreesWithAScanOnEverySmallArrayInBothForms()
    {
        foreach (int[] values in Sources.AllArrays(6, 0, 1, 2))
        {
            bool ascending = true;
            bool descending = true;
            for (int i = 1; i < values.Length; i++)
            {
                ascending &= values[i - 1] <= values[i];
                descending &= values[i - 1] >= values[i];
            }

            Assert.Equal(ascending, values.IsSorted());
            Assert.Equal(ascending, values.IsSorted((a, b) => a.CompareTo(b)));
            Assert.Equal(descending, values.IsSorted((a, b) => b.CompareTo(a)));
        }
    }

    [Fact]
    public void EqualNeighboursAreSorted()
    {
        Assert.True(new[] { 1, 1, 2, 2 }.IsSorted());
        Assert.True(new[] { 1, 1 }.IsSorted((a, b) => a.CompareTo(b)));
    }

    [Fact]
    public void IsSortedWorksOverEveryElementTypeThatCompares()
    {
        Assert.True(new[] { "a", "ab", "b" }.IsSorted());
        Assert.False(new[] { "b", "a" }.IsSorted());
        Assert.True(new[] { long.MinValue, long.MaxValue }.IsSorted());
        Assert.False(new[] { DateTime.MaxValue, DateTime.MinValue }.IsSorted());
    }

    [Fact]
    public void TheComparisonFormTakesAnElementTypeThatDoesNotCompare()
    {
        Box[] boxes = [new(1), new(2), new(3)];
        Assert.True(boxes.IsSorted((a, b) => a.V.CompareTo(b.V)));
        Assert.False(boxes.IsSorted((a, b) => b.V.CompareTo(a.V)));
    }

    [Fact]
    public void TheComparisonGetsThePreviousElementFirst()
    {
        var calls = new List<(int, int)>();
        new[] { 1, 2, 3 }.IsSorted((a, b) =>
        {
            calls.Add((a, b));
            return 0;
        });
        Assert.Equal([(1, 2), (2, 3)], calls);
    }

    [Fact]
    public void IsSortedOrdersThroughCompareToSoNaNSortsBelowEveryNumber()
    {
        Assert.True(new[] { double.NaN, 1.0 }.IsSorted());
        Assert.False(new[] { 1.0, double.NaN }.IsSorted());
        Assert.True(new[] { double.NaN, double.NaN, 1.0 }.IsSorted());
        Assert.False(new[] { 1.0, double.NaN, 2.0 }.IsSorted());
        Assert.True(new[] { double.NaN }.IsSorted());
        Assert.True(new[] { float.NaN, 1f }.IsSorted());
        Assert.False(new[] { 1f, float.NaN }.IsSorted());
    }

    [Fact]
    public void IsSortedStopsAtTheFirstPairOutOfOrder()
    {
        var plain = new Once<int>(new[] { 1, 2, 0 }.Concat(Sources.Naturals()));
        Assert.False(plain.IsSorted());
        Assert.Equal(3, plain.MoveNexts);
        Assert.Equal(1, plain.Disposes);

        var compared = new Once<int>(new[] { 1, 0 }.Concat(Sources.Naturals()));
        Assert.False(compared.IsSorted((a, b) => a.CompareTo(b)));
        Assert.Equal(2, compared.MoveNexts);
    }

    [Fact]
    public void IsSortedWalksAOnceOnlySourceOnce()
    {
        var plain = Sources.Once(1, 2, 3);
        Assert.True(plain.IsSorted());
        Assert.Equal(1, plain.Enumerations);

        var compared = Sources.Once(1, 2, 3);
        Assert.True(compared.IsSorted((a, b) => a.CompareTo(b)));
        Assert.Equal(1, compared.Enumerations);
    }

    [Fact]
    public void IsSortedRejectsNullArguments()
    {
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).IsSorted());
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).IsSorted((a, b) => 0));
        Assert.Throws<ArgumentNullException>(() => new[] { 1 }.IsSorted((Comparison<int>)null!));
    }

    // ------------------------------------------------------------ Counter

    [Fact]
    public void CounterGivesEachValuesFrequency()
    {
        Dictionary<int, int> counts = Counter.Of(new[] { 1, 2, 1, 3, 1 });
        Assert.Equal(3, counts.Count);
        Assert.Equal(3, counts[1]);
        Assert.Equal(1, counts[2]);
        Assert.Equal(1, counts[3]);
    }

    [Fact]
    public void CounterOfNothingIsAnEmptyMap() =>
        Assert.Empty(Counter.Of(Array.Empty<int>()));

    [Fact]
    public void CounterTakesAnyKeyTypeUnderItsOwnEquality()
    {
        Dictionary<string, int> words = Counter.Of(new[] { "a", "b", "a" });
        Assert.Equal(2, words["a"]);

        Dictionary<Box, int> records = Counter.Of(new[] { new Box(1), new Box(1) });
        Assert.Equal(2, records[new Box(1)]);

        // double.Equals, not ==: every NaN is the same key.
        Dictionary<double, int> doubles = Counter.Of(new[] { double.NaN, double.NaN, 0.0, -0.0 });
        Assert.Equal(2, doubles[double.NaN]);
    }

    [Fact]
    public void CounterWalksAOnceOnlySourceOnce()
    {
        var source = Sources.Once(1, 1, 2);
        Assert.Equal(2, Counter.Of(source)[1]);
        Assert.Equal(1, source.Enumerations);
        Assert.Equal(1, source.Disposes);
    }

    [Fact]
    public void CounterLeavesAMapOfItsOwn()
    {
        int[] values = [1, 2];
        Dictionary<int, int> first = Counter.Of(values);
        first[1] = 99;
        Assert.Equal(1, Counter.Of(values)[1]);
    }

    // ------------------------------------------------------------ AggregateMany

    private static readonly int[] Folded = [3, 1, 2];

    private static Once<int> FoldedSource() => new(Folded);

    private static int Add(int a, int x) => a + x;
    private static string Text(string a, int x) => a + x;
    private static long Product(long a, int x) => a * x;
    private static double Largest(double a, int x) => System.Math.Max(a, x);
    private static List<int> Keep(List<int> a, int x)
    {
        a.Add(x);
        return a;
    }

    private static bool AnyEven(bool a, int x) => a || x % 2 == 0;
    private static char Step(char a, int x) => (char)(a + x);
    private static decimal Half(decimal a, int x) => a + (x / 2m);

    private static void AssertOnceThrough(Once<int> source)
    {
        Assert.Equal(1, source.Enumerations);
        Assert.Equal(1, source.Disposes);
        Assert.Equal(Folded.Length, source.Yielded);
    }

    [Fact]
    public void AggregateManyWithTwoFolds()
    {
        var source = FoldedSource();
        var (a, b) = source.AggregateMany(Add, 0, Text, "");
        Assert.Equal(6, a);
        Assert.Equal("312", b);
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyWithThreeFolds()
    {
        var source = FoldedSource();
        var (a, b, c) = source.AggregateMany(Add, 0, Text, "", Product, 1L);
        Assert.Equal((6, "312", 6L), (a, b, c));
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyWithFourFolds()
    {
        var source = FoldedSource();
        var (a, b, c, d) = source.AggregateMany(Add, 0, Text, "", Product, 1L, Largest, double.NegativeInfinity);
        Assert.Equal((6, "312", 6L, 3.0), (a, b, c, d));
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyWithFiveFolds()
    {
        var source = FoldedSource();
        var (a, b, c, d, e) = source.AggregateMany(Add, 0, Text, "", Product, 1L, Largest, double.NegativeInfinity, Keep, new List<int>());
        Assert.Equal((6, "312", 6L, 3.0), (a, b, c, d));
        Assert.Equal(Folded, e);
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyWithSixFolds()
    {
        var source = FoldedSource();
        var (a, b, c, d, e, f) = source.AggregateMany(Add, 0, Text, "", Product, 1L, Largest, double.NegativeInfinity, Keep, new List<int>(), AnyEven, false);
        Assert.Equal((6, "312", 6L, 3.0, true), (a, b, c, d, f));
        Assert.Equal(Folded, e);
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyWithSevenFolds()
    {
        var source = FoldedSource();
        var (a, b, c, d, e, f, g) = source.AggregateMany(Add, 0, Text, "", Product, 1L, Largest, double.NegativeInfinity, Keep, new List<int>(), AnyEven, false, Step, 'a');
        Assert.Equal((6, "312", 6L, 3.0, true, 'g'), (a, b, c, d, f, g));
        Assert.Equal(Folded, e);
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyWithEightFolds()
    {
        var source = FoldedSource();
        var (a, b, c, d, e, f, g, h) = source.AggregateMany(Add, 0, Text, "", Product, 1L, Largest, double.NegativeInfinity, Keep, new List<int>(), AnyEven, false, Step, 'a', Half, 0m);
        Assert.Equal((6, "312", 6L, 3.0, true, 'g', 3m), (a, b, c, d, f, g, h));
        Assert.Equal(Folded, e);
        AssertOnceThrough(source);
    }

    [Fact]
    public void AggregateManyOverNothingGivesEverySeedBackUnchanged()
    {
        var seed = new List<int>();
        var (a, b, c, d, e, f, g, h) = Array.Empty<int>().AggregateMany(Add, 7, Text, "s", Product, 9L, Largest, 1.5, Keep, seed, AnyEven, true, Step, 'q', Half, 2.5m);
        Assert.Equal((7, "s", 9L, 1.5, true, 'q', 2.5m), (a, b, c, d, f, g, h));
        Assert.Same(seed, e);
    }

    [Fact]
    public void EachFoldIsALeftFoldAndTheFoldsRunInArgumentOrderPerElement()
    {
        var calls = new List<string>();

        int Trace(string name, int accumulator, int value)
        {
            calls.Add($"{name}:{accumulator}+{value}");
            return accumulator + value;
        }

        var (first, second, third) = new[] { 1, 2 }.AggregateMany(
            (a, x) => Trace("a", a, x), 0,
            (a, x) => Trace("b", a, x), 10,
            (a, x) => Trace("c", a, x), 100);

        Assert.Equal((3, 13, 103), (first, second, third));
        Assert.Equal(["a:0+1", "b:10+1", "c:100+1", "a:1+2", "b:11+2", "c:101+2"], calls);
    }

    // ------------------------------------------------------------ Windows

    [Fact]
    public void WindowsAgreesWithSlicesOnEverySmallArray()
    {
        foreach (int[] values in Sources.AllArrays(5, 0, 1))
        {
            for (int size = 1; size <= 7; size++)
            {
                int[][] expected = values.Length < size
                    ? []
                    : Enumerable.Range(0, values.Length - size + 1).Select(i => values[i..(i + size)]).ToArray();
                Assert.Equal(expected, values.Windows(size));
            }
        }
    }

    [Fact]
    public void WindowsOfSizeOneAndOfTheWholeLength()
    {
        Assert.Equal([[1], [2]], new[] { 1, 2 }.Windows(1));
        Assert.Equal([[1, 2, 3]], new[] { 1, 2, 3 }.Windows(3));
    }

    [Fact]
    public void WindowsOverlapByOneLessThanTheirSize()
    {
        int[][] windows = Enumerable.Range(0, 20).Windows(4).ToArray();
        for (int i = 1; i < windows.Length; i++)
        {
            Assert.Equal(windows[i - 1][1..], windows[i][..3]);
        }
    }

    [Theory]
    [InlineData(0)]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    public void WindowsRejectsASizeBelowOneAtTheCallAndBeforeTheSourceIsWalked(int size)
    {
        var source = Sources.Once(1, 2);
        Assert.Throws<ArgumentOutOfRangeException>(() => source.Windows(size));
        Assert.Equal(0, source.Enumerations);
    }

    [Fact]
    public void WindowsRejectsANullSourceAtTheCall() =>
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).Windows(1));

    [Fact]
    public void EachWindowIsAFreshArrayThatStaysAsItWasYielded()
    {
        int[][] windows = new[] { 1, 2, 3, 4 }.Windows(2).ToArray();
        Assert.Equal([[1, 2], [2, 3], [3, 4]], windows);
        Assert.Equal(windows.Length, windows.Distinct(ReferenceEqualityComparer.Instance as IEqualityComparer<int[]>).Count());

        windows[0][1] = 99;
        Assert.Equal(2, windows[1][0]);
    }

    [Fact]
    public void WindowsReadsNothingBeforeTheFirstStepAndOnlyWhatEachWindowNeeds()
    {
        var source = new Once<int>(Sources.Naturals());
        using IEnumerator<int[]> windows = source.Windows(3).GetEnumerator();
        Assert.Equal(0, source.Enumerations);

        Assert.True(windows.MoveNext());
        Assert.Equal(3, source.Yielded);
        Assert.True(windows.MoveNext());
        Assert.Equal(4, source.Yielded);
    }

    [Fact]
    public void WindowsOverAnEndlessSourceStopsWithATake()
    {
        var source = new Once<int>(Sources.Naturals());
        Assert.Equal([[0, 1], [1, 2]], source.Windows(2).Take(2));
        Assert.Equal(3, source.Yielded);
        Assert.Equal(1, source.Disposes);
    }

    // ------------------------------------------------------------ Transform

    [Fact]
    public void TransformReturnsTheSameListAndWritesIntoIt()
    {
        int[] array = [1, 2, 3];
        Assert.Same(array, array.Transform(x => x * 2));
        Assert.Equal([2, 4, 6], array);

        var list = new List<int> { 1, 2 };
        Assert.Same(list, list.Transform(x => x + 1));
        Assert.Equal([2, 3], list);
    }

    [Fact]
    public void TransformGoesFrontToBackSeeingWhatItHasAlreadyWritten()
    {
        int[] values = [1, 1, 1, 1];
        values.Transform(x => values.Sum() + x);
        // Each call adds the running sum of the array, which holds the elements already written.
        Assert.Equal([5, 9, 17, 33], values);
    }

    [Fact]
    public void TransformOverNothingCallsNothingAndHandsItBack()
    {
        int[] empty = [];
        Assert.Same(empty, empty.Transform(_ => throw new InvalidOperationException()));
    }

    [Fact]
    public void TransformKeepsTheElementType()
    {
        string[] words = ["a", "b"];
        IList<string> same = words.Transform(s => s + s);
        Assert.Equal(["aa", "bb"], same);
    }

    [Fact]
    public void TransformRejectsNullArguments()
    {
        Assert.Throws<ArgumentNullException>(() => ((IList<int>)null!).Transform(x => x));
        Assert.Throws<ArgumentNullException>(() => new[] { 1 }.Transform(null!));
    }

    [Fact]
    public void TransformStoppedByAnExceptionLeavesWhatItWroteInPlace()
    {
        int[] values = [1, 2, 3];
        Assert.Throws<InvalidOperationException>(() => values.Transform(x => x == 2 ? throw new InvalidOperationException() : x * 10));
        Assert.Equal([10, 2, 3], values);
    }

    // ------------------------------------------------------------ Sample

    [Fact]
    public void SampleOfZeroIsEmpty()
    {
        Assert.Empty(new[] { 1, 2 }.Sample(0));
        Assert.Empty(Array.Empty<int>().Sample(0));
    }

    [Fact]
    public void SampleOfEveryElementIsAnArrangementOfThem()
    {
        int[] sample = new[] { 1, 2, 3, 4 }.Sample(4);
        Array.Sort(sample);
        Assert.Equal([1, 2, 3, 4], sample);
    }

    [Theory]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    [InlineData(4)]
    [InlineData(int.MaxValue)]
    public void SampleRejectsACountOutsideTheInput(int k) =>
        Assert.Throws<ArgumentOutOfRangeException>(() => new[] { 1, 2, 3 }.Sample(k));

    [Fact]
    public void SampleRejectsANullList() =>
        Assert.Throws<ArgumentNullException>(() => ((IReadOnlyList<int>)null!).Sample(1));

    [Fact]
    public void SampleDrawsWithoutReplacement()
    {
        int[] values = Enumerable.Range(0, 50).ToArray();
        for (int round = 0; round < 200; round++)
        {
            int[] sample = values.Sample(50);
            Assert.Equal(50, sample.Distinct().Count());
        }
    }

    [Fact]
    public void SampleNeverReordersOrWritesToItsInput()
    {
        int[] array = [5, 4, 3, 2, 1];
        array.Sample(3);
        Assert.Equal([5, 4, 3, 2, 1], array);

        var list = new CountingList<int>([5, 4, 3]);
        list.Sample(2);
        Assert.Equal(0, list.Writes);
    }

    [Fact]
    public void SampleCountsARepeatedElementByPosition()
    {
        int[] sample = new[] { 7, 7, 7 }.Sample(2);
        Assert.Equal([7, 7], sample);
    }

    [Fact]
    public void SampleIsUniformOverOrderedDraws()
    {
        // Random.Shared takes no seed, so this cannot be replayed; the bound is far enough out
        // (chi-squared of 19 degrees at about one in 10^9) that a pass is what chance gives.
        const int n = 5;
        const int k = 2;
        const int perCell = 1000;
        const int cells = n * (n - 1);
        int[] values = Enumerable.Range(0, n).ToArray();
        var counts = new int[n * n];
        for (int i = 0; i < cells * perCell; i++)
        {
            int[] draw = values.Sample(k);
            counts[(draw[0] * n) + draw[1]]++;
        }

        double chiSquared = 0;
        for (int first = 0; first < n; first++)
        {
            for (int second = 0; second < n; second++)
            {
                if (first != second)
                {
                    double difference = counts[(first * n) + second] - perCell;
                    chiSquared += difference * difference / perCell;
                }
            }
        }

        Assert.InRange(chiSquared, 0, 90);
    }

    [Fact]
    public void SampleReachesEveryPositionOfAMuchLongerList()
    {
        int[] values = Enumerable.Range(0, 64).ToArray();
        var seen = new HashSet<int>();
        for (int round = 0; round < 20000 && seen.Count < 64; round++)
        {
            seen.UnionWith(values.Sample(1));
        }
        Assert.Equal(64, seen.Count);
    }

    // ------------------------------------------------------------ Merge

    [Fact]
    public void MergeAgreesWithAStableSortOfTheTwoOnEverySmallSortedPair()
    {
        foreach (int[] a in Sources.AllArrays(4, 0, 1, 2).Where(v => v.IsAscending()))
        {
            foreach (int[] b in Sources.AllArrays(4, 0, 1, 2).Where(v => v.IsAscending()))
            {
                int[] expected = a.Concat(b).OrderBy(x => x).ToArray();
                Assert.Equal(expected, a.Merge(b));
            }
        }
    }

    [Fact]
    public void MergeTakesTheElementOfTheFirstSequenceOnATie()
    {
        Tagged[] a = [new(1, "a1"), new(2, "a2"), new(2, "a3")];
        Tagged[] b = [new(1, "b1"), new(2, "b2"), new(3, "b3")];
        Assert.Equal(["a1", "b1", "a2", "a3", "b2", "b3"], a.Merge(b).Select(t => t.Tag));
    }

    [Fact]
    public void MergeOrdersThroughCompareTo()
    {
        Assert.Equal(["a", "b", "c"], new[] { "a", "c" }.Merge(["b"]));
        Assert.Equal([double.NaN, 1.0, 2.0], new[] { 1.0 }.Merge([double.NaN, 2.0]));
    }

    [Fact]
    public void MergeOfUnsortedInputKeepsEveryElementAndNeverThrows()
    {
        foreach (int[] a in Sources.AllArrays(3, 2, 0, 1))
        {
            foreach (int[] b in Sources.AllArrays(3, 2, 0, 1))
            {
                int[] merged = a.Merge(b).ToArray();
                Assert.Equal(a.Concat(b).Order(), merged.Order());
            }
        }
    }

    [Fact]
    public void MergeLeavesItsInputsAlone()
    {
        var a = new List<int> { 1, 3 };
        int[] b = [2, 4];
        a.Merge(b).ToArray();
        Assert.Equal([1, 3], a);
        Assert.Equal([2, 4], b);
    }

    [Fact]
    public void MergeRejectsNullAtTheCall()
    {
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).Merge([1]));
        Assert.Throws<ArgumentNullException>(() => new[] { 1 }.Merge(null!));
    }

    [Fact]
    public void MergeWalksNothingBeforeTheFirstStepAndATakeStopsTheWork()
    {
        var a = new Once<int>(Sources.Naturals().Select(i => i * 2));
        var b = new Once<int>(Sources.Naturals().Select(i => (i * 2) + 1));

        IEnumerable<int> merged = a.Merge(b);
        Assert.Equal(0, a.Enumerations);
        Assert.Equal(0, b.Enumerations);

        Assert.Equal([0, 1, 2, 3, 4], merged.Take(5));
        // One element ahead on each side at most, and both sides closed.
        Assert.InRange(a.Yielded, 3, 4);
        Assert.InRange(b.Yielded, 2, 3);
        Assert.Equal(1, a.Disposes);
        Assert.Equal(1, b.Disposes);
    }

    [Fact]
    public void MergeEachInputIsWalkedOnceAndNeverPastItsEnd()
    {
        var a = Sources.Once(1, 3);
        var b = Sources.Once(2);
        Assert.Equal([1, 2, 3], a.Merge(b));
        Assert.Equal(1, a.Enumerations);
        Assert.Equal(1, b.Enumerations);
        Assert.Equal(3, a.MoveNexts);
        Assert.Equal(2, b.MoveNexts);
    }

    [Fact]
    public void MergeWithOneSideEmptyIsTheOtherSide()
    {
        Assert.Equal([1, 2], Array.Empty<int>().Merge([1, 2]));
        Assert.Equal([1, 2], new[] { 1, 2 }.Merge([]));
        Assert.Empty(Array.Empty<int>().Merge([]));
    }

    // ------------------------------------------------------------ ChunkBy

    [Fact]
    public void ChunkByCutsWherePredicateFails() =>
        Assert.Equal([[1, 1], [2], [3, 3]], new[] { 1, 1, 2, 3, 3 }.ChunkBy((a, b) => a == b));

    [Fact]
    public void ChunkByAgreesWithAHandWrittenLoopOnEverySmallArray()
    {
        foreach (int[] values in Sources.AllArrays(6, 0, 1, 2))
        {
            var expected = new List<int[]>();
            int start = 0;
            for (int i = 1; i <= values.Length; i++)
            {
                if (i == values.Length || values[i - 1] > values[i])
                {
                    expected.Add(values[start..i]);
                    start = i;
                }
            }

            Assert.Equal(expected, values.ChunkBy((a, b) => a <= b));
        }
    }

    [Fact]
    public void ChunkByPredicateIsBinaryOnNeighboursInOrder()
    {
        var calls = new List<(int, int)>();
        new[] { 1, 2, 3 }.ChunkBy((a, b) =>
        {
            calls.Add((a, b));
            return true;
        }).ToArray();
        Assert.Equal([(1, 2), (2, 3)], calls);
    }

    [Fact]
    public void ChunkByComparesNeighboursAndNotTheStartOfTheRun()
    {
        // Each neighbour differs by one, so this stays one run though the ends differ by three.
        Assert.Equal([[1, 2, 3, 4]], new[] { 1, 2, 3, 4 }.ChunkBy((a, b) => b - a == 1));
    }

    [Fact]
    public void ChunkByOverNothingHasNoRunsAndOverOneElementHasOneAndCallsNothing()
    {
        Assert.Empty(Array.Empty<int>().ChunkBy((_, _) => throw new InvalidOperationException()));
        Assert.Equal([[1]], new[] { 1 }.ChunkBy((_, _) => throw new InvalidOperationException()));
    }

    [Fact]
    public void ChunkByKeepsTheFinalRun() =>
        Assert.Equal([[1], [2]], new[] { 1, 2 }.ChunkBy((a, b) => a == b));

    [Fact]
    public void EachRunIsAFreshArray()
    {
        int[][] runs = new[] { 1, 1, 2, 2 }.ChunkBy((a, b) => a == b).ToArray();
        Assert.Equal([[1, 1], [2, 2]], runs);
        runs[0][0] = 99;
        Assert.Equal([2, 2], runs[1]);
    }

    [Fact]
    public void ChunkByRejectsNullAtTheCall()
    {
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).ChunkBy((a, b) => true));
        Assert.Throws<ArgumentNullException>(() => new[] { 1 }.ChunkBy(null!));
    }

    [Fact]
    public void ChunkByWalksNothingBeforeTheFirstStepAndATakeStopsTheWork()
    {
        var source = new Once<int>(Sources.Naturals());
        IEnumerable<int[]> runs = source.ChunkBy((a, b) => b % 3 != 0);
        Assert.Equal(0, source.Enumerations);

        Assert.Equal([[0, 1, 2], [3, 4, 5]], runs.Take(2));
        // A run ends when the element after it is read, and nothing past that.
        Assert.Equal(7, source.Yielded);
        Assert.Equal(1, source.Disposes);
    }

    [Fact]
    public void ChunkByWalksAOnceOnlySourceOnce()
    {
        var source = Sources.Once(1, 1, 2);
        Assert.Equal([[1, 1], [2]], source.ChunkBy((a, b) => a == b));
        Assert.Equal(1, source.Enumerations);
    }

    // ------------------------------------------------------------ ZipLongest

    [Fact]
    public void ZipLongestFillsTheShorterSideEitherWay()
    {
        Assert.Equal([(1, 3), (2, 0)], new[] { 1, 2 }.ZipLongest([3], 0));
        Assert.Equal([(1, 3), (0, 4)], new[] { 1 }.ZipLongest([3, 4], 0));
    }

    [Fact]
    public void ZipLongestIsAsLongAsTheLongerSide()
    {
        foreach (int[] a in Sources.AllArrays(4, 0, 1))
        {
            foreach (int[] b in Sources.AllArrays(4, 0, 1))
            {
                const int fill = -1;
                int length = System.Math.Max(a.Length, b.Length);
                var expected = Enumerable.Range(0, length).Select(i =>
                    (i < a.Length ? a[i] : fill, i < b.Length ? b[i] : fill));
                Assert.Equal(expected, a.ZipLongest(b, fill));
            }
        }
    }

    [Fact]
    public void ZipLongestOfTwoEmptySequencesIsEmpty() =>
        Assert.Empty(Array.Empty<int>().ZipLongest([], 1));

    [Fact]
    public void ZipLongestNamesItsPairsAndTakesAnyOneElementType()
    {
        var (first, second) = new[] { "a" }.ZipLongest(["b", "c"], "-").Last();
        Assert.Equal("-", first);
        Assert.Equal("c", second);

        var pair = new[] { 1.5 }.ZipLongest([], 9.5).Single();
        Assert.Equal(1.5, pair.First);
        Assert.Equal(9.5, pair.Second);

        // A null fill is a value like any other.
        Assert.Equal([("a", null)], new string?[] { "a" }.ZipLongest([], null));
    }

    [Fact]
    public void ZipLongestRejectsNullAtTheCall()
    {
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).ZipLongest([1], 0));
        Assert.Throws<ArgumentNullException>(() => new[] { 1 }.ZipLongest(null!, 0));
    }

    [Fact]
    public void ZipLongestWalksNothingBeforeTheFirstStepAndATakeStopsTheWork()
    {
        var a = new Once<int>(Sources.Naturals());
        var b = new Once<int>(Sources.Naturals());
        IEnumerable<(int First, int Second)> pairs = a.ZipLongest(b, -1);
        Assert.Equal(0, a.Enumerations);
        Assert.Equal(0, b.Enumerations);

        Assert.Equal([(0, 0), (1, 1)], pairs.Take(2));
        Assert.Equal(2, a.Yielded);
        Assert.Equal(2, b.Yielded);
        Assert.Equal(1, a.Disposes);
        Assert.Equal(1, b.Disposes);
    }

    [Fact]
    public void ZipLongestNeverAsksASideAgainAfterItEnded()
    {
        var shortSide = Sources.Once(1);
        var longSide = Sources.Once(2, 3, 4);
        shortSide.ZipLongest(longSide, 0).ToArray();
        Assert.Equal(2, shortSide.MoveNexts);
        Assert.Equal(4, longSide.MoveNexts);
    }
}
