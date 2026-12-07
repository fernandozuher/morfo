using Morfo.Combinatorics;
using Xunit;

namespace Morfo.Tests;

public class CombinatoricsTests
{
    /// Every r-subset of positions, in increasing lexicographic order, by recursion.
    private static IEnumerable<int[]> PositionsChosen(int n, int r, int from = 0)
    {
        if (r == 0)
        {
            yield return [];
            yield break;
        }

        for (int first = from; first <= n - r; first++)
        {
            foreach (int[] rest in PositionsChosen(n, r - 1, first + 1))
            {
                yield return [first, .. rest];
            }
        }
    }

    /// Every ordered r-tuple of positions, by recursion over the unused ones, in order.
    private static IEnumerable<int[]> PositionsArranged(int n, int r, int[]? taken = null)
    {
        taken ??= [];
        if (taken.Length == r)
        {
            yield return taken;
            yield break;
        }

        for (int next = 0; next < n; next++)
        {
            if (!taken.Contains(next))
            {
                foreach (int[] whole in PositionsArranged(n, r, [.. taken, next]))
                {
                    yield return whole;
                }
            }
        }
    }

    private static int[] At(int[] values, int[] positions) => positions.Select(p => values[p]).ToArray();

    private static readonly int[] Sample = [5, 2, 2, 9, 1, 7];

    // ------------------------------------------------------------ Combinations

    [Fact]
    public void CombinationsFollowThePositionsOfTheInputInOrder()
    {
        for (int n = 0; n <= Sample.Length; n++)
        {
            int[] values = Sample[..n];
            for (int r = 0; r <= n + 2; r++)
            {
                int[][] expected = r > n ? [] : PositionsChosen(n, r).Select(p => At(values, p)).ToArray();
                Assert.Equal(expected, values.Combinations(r));
            }
        }
    }

    [Fact]
    public void CombinationsOfZeroIsExactlyOneEmptySelection()
    {
        Assert.Equal([[]], new[] { 1, 2 }.Combinations(0));
        Assert.Equal([[]], Array.Empty<int>().Combinations(0));
    }

    [Fact]
    public void CombinationsAboveTheLengthYieldNothing()
    {
        Assert.Empty(new[] { 1 }.Combinations(2));
        Assert.Empty(Array.Empty<int>().Combinations(1));
    }

    [Theory]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    public void CombinationsRejectANegativeSizeAtTheCallBeforeTheSourceIsWalked(int r)
    {
        var source = Sources.Once(1, 2);
        Assert.Throws<ArgumentOutOfRangeException>(() => source.Combinations(r));
        Assert.Equal(0, source.Enumerations);
    }

    [Fact]
    public void CombinationsRejectANullSourceAtTheCall() =>
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).Combinations(1));

    [Fact]
    public void CombinationsKeepDuplicatesByPosition() =>
        Assert.Equal([[1, 1], [1, 1], [1, 1]], new[] { 1, 1, 1 }.Combinations(2));

    [Fact]
    public void CombinationsTakeAnyElementType() =>
        Assert.Equal([["a", "b"], ["a", "c"], ["b", "c"]], new[] { "a", "b", "c" }.Combinations(2));

    [Fact]
    public void EachCombinationIsAFreshArray()
    {
        int[][] all = new[] { 1, 2, 3 }.Combinations(2).ToArray();
        Assert.Equal([[1, 2], [1, 3], [2, 3]], all);
        all[0][0] = 99;
        Assert.Equal([1, 3], all[1]);
    }

    [Fact]
    public void CombinationsMaterializeTheSourceOnTheFirstStepAndNotBefore()
    {
        var source = Sources.Once(1, 2, 3);
        using IEnumerator<int[]> combinations = source.Combinations(2).GetEnumerator();
        Assert.Equal(0, source.Enumerations);

        Assert.True(combinations.MoveNext());
        Assert.Equal(3, source.Yielded);
        Assert.Equal(1, source.Disposes);
    }

    [Fact]
    public void CombinationsAreSafeOnAOnceOnlySource()
    {
        var source = Sources.Once(1, 2, 3);
        Assert.Equal(3, source.Combinations(2).Count());
        Assert.Equal(1, source.Enumerations);
    }

    [Fact]
    public void CombinationsCanBeWalkedAgainOverARepeatableSource()
    {
        IEnumerable<int[]> combinations = new[] { 1, 2, 3 }.Combinations(2);
        Assert.Equal(combinations.ToArray(), combinations.ToArray());
    }

    [Fact]
    public void CombinationsLeaveTheInputAlone()
    {
        int[] values = [3, 1, 2];
        values.Combinations(2).ToArray();
        Assert.Equal([3, 1, 2], values);
    }

    [Fact]
    public void CombinationsOfAnExplosiveSizeStayLazy()
    {
        // C(1000, 500) has about 300 digits.
        int[] values = Enumerable.Range(0, 1000).ToArray();
        int[][] first = values.Combinations(500).Take(2).ToArray();
        Assert.Equal(values[..500], first[0]);
        Assert.Equal([.. values[..499], 500], first[1]);
    }

    [Fact]
    public void CombinationsOfAnEnormousSizeAreEmptyWithoutBuildingAnything()
    {
        Assert.Empty(new[] { 1, 2 }.Combinations(int.MaxValue));
        Assert.Empty(Array.Empty<int>().Combinations(int.MaxValue));
    }

    // ------------------------------------------------------------ Permutations

    [Fact]
    public void PermutationsFollowThePositionsOfTheInputInOrder()
    {
        for (int n = 0; n <= Sample.Length; n++)
        {
            int[] values = Sample[..n];
            for (int r = 0; r <= n + 2; r++)
            {
                int[][] expected = r > n ? [] : PositionsArranged(n, r).Select(p => At(values, p)).ToArray();
                Assert.Equal(expected, values.Permutations(r));
            }
        }
    }

    [Fact]
    public void PermutationsOfZeroIsExactlyOneEmptyArrangement()
    {
        Assert.Equal([[]], new[] { 1, 2 }.Permutations(0));
        Assert.Equal([[]], Array.Empty<int>().Permutations(0));
    }

    [Fact]
    public void PermutationsAboveTheLengthYieldNothing()
    {
        Assert.Empty(new[] { 1 }.Permutations(2));
        Assert.Empty(Array.Empty<int>().Permutations(1));
    }

    [Theory]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    public void PermutationsRejectANegativeSizeAtTheCallBeforeTheSourceIsWalked(int r)
    {
        var source = Sources.Once(1, 2);
        Assert.Throws<ArgumentOutOfRangeException>(() => source.Permutations(r));
        Assert.Equal(0, source.Enumerations);
    }

    [Fact]
    public void PermutationsRejectANullSourceAtTheCall() =>
        Assert.Throws<ArgumentNullException>(() => ((IEnumerable<int>)null!).Permutations(1));

    [Fact]
    public void PermutationsKeepDuplicatesByPosition() =>
        Assert.Equal([[1, 1], [1, 1]], new[] { 1, 1 }.Permutations(2));

    [Fact]
    public void PermutationsTakeAnyElementType() =>
        Assert.Equal([["a", "b"], ["b", "a"]], new[] { "a", "b" }.Permutations(2));

    [Fact]
    public void EachPermutationIsAFreshArray()
    {
        int[][] all = new[] { 1, 2 }.Permutations(2).ToArray();
        Assert.Equal([[1, 2], [2, 1]], all);
        all[0][0] = 99;
        Assert.Equal([2, 1], all[1]);
    }

    [Fact]
    public void PermutationsMaterializeTheSourceOnTheFirstStepAndNotBefore()
    {
        var source = Sources.Once(1, 2, 3);
        using IEnumerator<int[]> permutations = source.Permutations(2).GetEnumerator();
        Assert.Equal(0, source.Enumerations);

        Assert.True(permutations.MoveNext());
        Assert.Equal(3, source.Yielded);
        Assert.Equal(1, source.Disposes);
    }

    [Fact]
    public void PermutationsAreSafeOnAOnceOnlySource()
    {
        var source = Sources.Once(1, 2, 3);
        Assert.Equal(6, source.Permutations(3).Count());
        Assert.Equal(1, source.Enumerations);
    }

    [Fact]
    public void PermutationsCanBeWalkedAgainOverARepeatableSource()
    {
        IEnumerable<int[]> permutations = new[] { 1, 2, 3 }.Permutations(2);
        Assert.Equal(permutations.ToArray(), permutations.ToArray());
    }

    [Fact]
    public void PermutationsLeaveTheInputAlone()
    {
        int[] values = [3, 1, 2];
        values.Permutations(3).ToArray();
        Assert.Equal([3, 1, 2], values);
    }

    [Fact]
    public void PermutationsOfAnExplosiveSizeStayLazy()
    {
        int[] values = Enumerable.Range(0, 1000).ToArray();
        int[][] first = values.Permutations(1000).Take(2).ToArray();
        Assert.Equal(values, first[0]);
        Assert.Equal([.. values[..998], 999, 998], first[1]);
    }

    [Fact]
    public void PermutationsOfAnEnormousSizeAreEmptyWithoutBuildingAnything()
    {
        Assert.Empty(new[] { 1, 2 }.Permutations(int.MaxValue));
        Assert.Empty(Array.Empty<int>().Permutations(int.MaxValue));
    }

    [Fact]
    public void NothingHereRecursesSoASmallStackHoldsAHugeSelection()
    {
        Exception? failure = null;
        var worker = new Thread(
            () =>
            {
                try
                {
                    int[] values = Enumerable.Range(0, 200_000).ToArray();
                    Assert.Equal(values[..100_000], values.Combinations(100_000).First());
                    Assert.Equal(values, values.Permutations(200_000).First());
                    Assert.True(values.NextPermutation());
                    Assert.True(values.PrevPermutation());
                }
                catch (Exception e)
                {
                    failure = e;
                }
            },
            maxStackSize: 128 * 1024);
        worker.Start();
        worker.Join();
        Assert.Null(failure);
    }

    // ------------------------------------------------------------ Next and Prev

    private static int CompareLex(int[] a, int[] b)
    {
        for (int i = 0; i < a.Length; i++)
        {
            int order = a[i].CompareTo(b[i]);
            if (order != 0)
            {
                return order;
            }
        }
        return 0;
    }

    /// The distinct arrangements in ascending lexicographic order, by sorting all of them.
    private static List<int[]> DistinctArrangements(int[] values)
    {
        var distinct = new Dictionary<string, int[]>();
        foreach (int[] positions in PositionsArranged(values.Length, values.Length))
        {
            int[] arrangement = At(values, positions);
            distinct[string.Join(",", arrangement)] = arrangement;
        }

        List<int[]> ordered = distinct.Values.ToList();
        ordered.Sort(CompareLex);
        return ordered;
    }

    [Fact]
    public void NextPermutationWalksEveryDistinctArrangementInOrderAndWrapsAround()
    {
        foreach (int[] start in Sources.AllArrays(6, 0, 1, 2).Where(a => a.Length > 0 && a.IsAscending()))
        {
            List<int[]> expected = DistinctArrangements(start);
            int[] current = (int[])start.Clone();
            for (int i = 0; i < expected.Count; i++)
            {
                Assert.Equal(expected[i], current);
                bool moved = current.NextPermutation();
                Assert.Equal(i < expected.Count - 1, moved);
            }

            Assert.Equal(start, current);
        }
    }

    [Fact]
    public void PrevPermutationWalksEveryDistinctArrangementBackwardsAndWrapsAround()
    {
        foreach (int[] start in Sources.AllArrays(6, 0, 1, 2).Where(a => a.Length > 0 && a.IsAscending()))
        {
            List<int[]> expected = DistinctArrangements(start);
            expected.Reverse();
            int[] current = expected[0].ToArray();
            for (int i = 0; i < expected.Count; i++)
            {
                Assert.Equal(expected[i], current);
                bool moved = current.PrevPermutation();
                Assert.Equal(i < expected.Count - 1, moved);
            }

            Assert.Equal(expected[0], current);
        }
    }

    [Fact]
    public void AStepAndItsOppositeReturnToTheStart()
    {
        foreach (int[] start in Sources.AllArrays(5, 0, 1, 2))
        {
            int[] current = (int[])start.Clone();
            if (current.NextPermutation())
            {
                current.PrevPermutation();
                Assert.Equal(start, current);
            }

            current = (int[])start.Clone();
            if (current.PrevPermutation())
            {
                current.NextPermutation();
                Assert.Equal(start, current);
            }
        }
    }

    [Fact]
    public void AnEmptyOrSingleElementListHasNoNextOrPrevAndIsLeftAlone()
    {
        int[] empty = [];
        Assert.False(empty.NextPermutation());
        Assert.False(empty.PrevPermutation());

        int[] one = [7];
        Assert.False(one.NextPermutation());
        Assert.False(one.PrevPermutation());
        Assert.Equal([7], one);

        var list = new CountingList<int>([1]);
        list.NextPermutation();
        list.PrevPermutation();
        Assert.Equal(0, list.Writes);
    }

    [Fact]
    public void NextAndPrevWorkOnAList()
    {
        var list = new List<int> { 1, 2 };
        Assert.True(list.NextPermutation());
        Assert.Equal([2, 1], list);
        Assert.False(list.NextPermutation());
        Assert.Equal([1, 2], list);
        Assert.False(list.PrevPermutation());
        Assert.Equal([2, 1], list);
    }

    [Fact]
    public void NextAndPrevOrderByCompareTo()
    {
        string[] words = ["a", "b"];
        Assert.True(words.NextPermutation());
        Assert.Equal(["b", "a"], words);
        Assert.True(words.PrevPermutation());
        Assert.Equal(["a", "b"], words);
    }

    [Fact]
    public void NextAndPrevRejectANullList()
    {
        Assert.Throws<ArgumentNullException>(() => ((IList<int>)null!).NextPermutation());
        Assert.Throws<ArgumentNullException>(() => ((IList<int>)null!).PrevPermutation());
    }

    [Fact]
    public void NextAndPrevStepAVeryLongListWithoutRecursion()
    {
        int[] values = Enumerable.Range(0, 1_000_000).ToArray();
        Assert.True(values.NextPermutation());
        Assert.Equal(999_999, values[^2]);
        Assert.Equal(999_998, values[^1]);
        Assert.True(values.PrevPermutation());
        Assert.Equal(999_998, values[^2]);
    }
}

internal static class ArrayChecks
{
    public static bool IsAscending(this int[] values) => values.Zip(values.Skip(1)).All(p => p.First <= p.Second);
}
