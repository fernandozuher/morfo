using System.Numerics;
using Morfo.Collections;
using Morfo.Combinatorics;
using Morfo.Math;
using Morfo.Nullish;
using Morfo.Search;
using Morfo.Strings;
using Xunit;

namespace Morfo.Tests;

/// Each cost a Concern row states that applies to C#: comparisons and calls counted, and
/// allocated bytes held against the size of the input. Nothing here reads a clock.
public class CostTests
{
    private const int N = 1 << 12;

    private static int[] Ascending(int n) => Enumerable.Range(0, n).ToArray();

    private static Counted[] Counting(Tally tally, IEnumerable<int> values) =>
        values.Select((v, i) => new Counted(v, tally, i)).ToArray();

    /// floor(log2 n) + 1: how many halvings a range of n can take before it is empty.
    private static int Halvings(int n) => BitOperations.Log2((uint)n) + 1;

    private static long ArrayBytes(int n) => Alloc.Bytes(() => GC.KeepAlive(new int[n]));
    private static long StringBytes(int n) => Alloc.Bytes(() => GC.KeepAlive(new string('x', n)));

    // ------------------------------------------------------------ search

    [Theory]
    [InlineData(1)]
    [InlineData(2)]
    [InlineData(7)]
    [InlineData(8)]
    [InlineData(1000)]
    [InlineData(N)]
    public void TheBoundsMakeOneComparisonPerHalvingOverAList(int n)
    {
        for (int x = -1; x <= n; x += System.Math.Max(1, n / 16))
        {
            var tally = new Tally();
            var list = new CountingList<Counted>(Counting(tally, Enumerable.Range(0, n)));
            var key = new Counted(x, tally);

            list.LowerBound(key);
            long lower = tally.Compares;
            Assert.InRange(lower, 1, Halvings(n));
            Assert.Equal(lower, list.Reads);

            list.UpperBound(key);
            long upper = tally.Compares - lower;
            Assert.InRange(upper, 1, Halvings(n));
        }
    }

    [Theory]
    [InlineData(1)]
    [InlineData(8)]
    [InlineData(1000)]
    [InlineData(N)]
    public void TheBoundsMakeOneComparisonPerHalvingOverASpan(int n)
    {
        var tally = new Tally();
        Counted[] values = Counting(tally, Enumerable.Range(0, n));
        var key = new Counted(n / 2, tally);

        new ReadOnlySpan<Counted>(values).LowerBound(key);
        long lower = tally.Compares;
        Assert.InRange(lower, 1, Halvings(n));

        new ReadOnlySpan<Counted>(values).UpperBound(key);
        Assert.InRange(tally.Compares - lower, 1, Halvings(n));
    }

    [Fact]
    public void TheBoundsAllocateNothing()
    {
        int[] values = Ascending(N);
        IList<int> list = values;
        int found = 0;
        Assert.Equal(0, Alloc.Bytes(() => found += list.LowerBound(N / 3)));
        Assert.Equal(0, Alloc.Bytes(() => found += list.UpperBound(N / 3)));
        Assert.Equal(0, Alloc.Bytes(() => found += new ReadOnlySpan<int>(values).LowerBound(N / 3)));
        Assert.Equal(0, Alloc.Bytes(() => found += new ReadOnlySpan<int>(values).UpperBound(N / 3)));
        Assert.True(found >= 0);
    }

    // ------------------------------------------------------------ reduce_many

    [Fact]
    public void AggregateManyCallsEachOperationOncePerElementInOneTraversal()
    {
        foreach (int n in new[] { N, 2 * N })
        {
            long first = 0, second = 0, third = 0;
            var source = new Once<int>(Ascending(n));
            source.AggregateMany(
                (a, x) =>
                {
                    first++;
                    return a + x;
                },
                0,
                (a, x) =>
                {
                    second++;
                    return a + x;
                },
                0L,
                (a, x) =>
                {
                    third++;
                    return a;
                },
                "");

            Assert.Equal(n, first);
            Assert.Equal(n, second);
            Assert.Equal(n, third);
            Assert.Equal(1, source.Enumerations);
        }
    }

    [Fact]
    public void AggregateManyAllocatesNothingThatGrowsWithTheInput()
    {
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);
        long smallBytes = Alloc.Bytes(() => small.AggregateMany((a, x) => a + x, 0, (a, x) => a + x, 0L));
        long largeBytes = Alloc.Bytes(() => large.AggregateMany((a, x) => a + x, 0, (a, x) => a + x, 0L));
        Assert.Equal(smallBytes, largeBytes);
    }

    // ------------------------------------------------------------ is_sorted

    [Fact]
    public void IsSortedMakesOneComparisonPerNeighbouringPairAndStopsAtTheFirstBreak()
    {
        foreach (int n in new[] { N, 2 * N })
        {
            var tally = new Tally();
            Assert.True(Counting(tally, Ascending(n)).IsSorted());
            Assert.Equal(n - 1, tally.Compares);

            long calls = 0;
            Comparison<int> order = (a, b) =>
            {
                calls++;
                return a.CompareTo(b);
            };
            Assert.True(Ascending(n).IsSorted(order));
            Assert.Equal(n - 1, calls);
        }

        var broken = new Tally();
        int[] values = [0, 1, 2, -1, 4, 5];
        Assert.False(Counting(broken, values).IsSorted());
        Assert.Equal(3, broken.Compares);
    }

    [Fact]
    public void IsSortedAllocatesNothingThatGrowsWithTheInput()
    {
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);
        Assert.Equal(Alloc.Bytes(() => small.IsSorted()), Alloc.Bytes(() => large.IsSorted()));
        Assert.Equal(
            Alloc.Bytes(() => small.IsSorted((a, b) => a.CompareTo(b))),
            Alloc.Bytes(() => large.IsSorted((a, b) => a.CompareTo(b))));
    }

    // ------------------------------------------------------------ transform

    [Fact]
    public void TransformCallsTheFunctionOncePerElementAndAllocatesNothing()
    {
        foreach (int n in new[] { N, 2 * N })
        {
            long calls = 0;
            int[] values = Ascending(n);
            values.Transform(x =>
            {
                calls++;
                return x + 1;
            });
            Assert.Equal(n, calls);
        }

        int[] array = Ascending(N);
        IList<int> list = array;
        Assert.Equal(0, Alloc.Bytes(() => list.Transform(static x => x + 1)));
    }

    // ------------------------------------------------------------ windows

    [Fact]
    public void WindowsCostsOneFreshArrayOfItsSizePerItem()
    {
        const int size = 3;
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);

        static void Drain(int[] source)
        {
            foreach (int[] window in source.Windows(size))
            {
                GC.KeepAlive(window);
            }
        }

        long grew = Alloc.Bytes(() => Drain(large)) - Alloc.Bytes(() => Drain(small));
        Assert.Equal(N * ArrayBytes(size), grew);
    }

    // ------------------------------------------------------------ sample

    [Fact]
    public void SampleReadsKElementsWhateverTheSizeOfTheInput()
    {
        foreach (int n in new[] { 1 << 10, 1 << 20 })
        {
            var list = new CountingList<int>(Ascending(n));
            list.Sample(16);
            Assert.Equal(16, list.Reads);
            Assert.Equal(0, list.Writes);
        }
    }

    [Fact]
    public void SampleAllocatesOnlyInProportionToK()
    {
        IReadOnlyList<int> small = Ascending(1 << 10);
        IReadOnlyList<int> large = Ascending(1 << 20);
        Assert.Equal(Alloc.Bytes(() => small.Sample(16)), Alloc.Bytes(() => large.Sample(16)));
    }

    // ------------------------------------------------------------ merge

    [Fact]
    public void MergeMakesAtMostOneComparisonPerElementProduced()
    {
        foreach (int n in new[] { N, 2 * N })
        {
            var interleaved = new Tally();
            Counted[] evens = Counting(interleaved, Enumerable.Range(0, n).Select(i => i * 2));
            Counted[] odds = Counting(interleaved, Enumerable.Range(0, n).Select(i => (i * 2) + 1));
            Assert.Equal(2 * n, evens.Merge(odds).Count());
            Assert.Equal((2 * n) - 1, interleaved.Compares);

            var disjoint = new Tally();
            Counted[] below = Counting(disjoint, Enumerable.Range(0, n));
            Counted[] above = Counting(disjoint, Enumerable.Range(n, n));
            Assert.Equal(2 * n, below.Merge(above).Count());
            Assert.Equal(n, disjoint.Compares);
        }
    }

    [Fact]
    public void MergeAllocatesNothingThatGrowsWithTheInput()
    {
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);

        long total = 0;

        void Drain(int[] a, int[] b)
        {
            foreach (int value in a.Merge(b))
            {
                total += value;
            }
        }

        Assert.Equal(Alloc.Bytes(() => Drain(small, small)), Alloc.Bytes(() => Drain(large, large)));
        Assert.True(total > 0);
    }

    // ------------------------------------------------------------ chunk_by

    [Fact]
    public void ChunkByCallsThePredicateOncePerNeighbouringPair()
    {
        foreach (int n in new[] { 1, 2, N, 2 * N })
        {
            long calls = 0;
            Ascending(n).ChunkBy((a, b) =>
            {
                calls++;
                return a % 2 == b % 2;
            }).Count();
            Assert.Equal(n - 1, calls);
        }
    }

    [Fact]
    public void ChunkByCostsOneFreshArrayPerRun()
    {
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);

        static void Drain(int[] source)
        {
            foreach (int[] run in source.ChunkBy((_, _) => false))
            {
                GC.KeepAlive(run);
            }
        }

        long grew = Alloc.Bytes(() => Drain(large)) - Alloc.Bytes(() => Drain(small));
        Assert.Equal(N * ArrayBytes(1), grew);
    }

    // ------------------------------------------------------------ zip_longest

    [Fact]
    public void ZipLongestAllocatesNothingThatGrowsWithTheInput()
    {
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);

        long total = 0;

        void Drain(int[] a, int[] b)
        {
            foreach ((int first, int second) in a.ZipLongest(b, -1))
            {
                total += first + second;
            }
        }

        Assert.Equal(Alloc.Bytes(() => Drain(small, small)), Alloc.Bytes(() => Drain(large, large)));
        Assert.True(total > 0);
    }

    [Fact]
    public void ZipLongestAsksEachSideOncePerElementAndOnceMoreForItsEnd()
    {
        foreach (int n in new[] { N, 2 * N })
        {
            var a = new Once<int>(Ascending(n));
            var b = new Once<int>(Ascending(n / 2));
            Assert.Equal(n, a.ZipLongest(b, -1).Count());
            Assert.Equal(n + 1, a.MoveNexts);
            Assert.Equal((n / 2) + 1, b.MoveNexts);
        }
    }

    // ------------------------------------------------------------ counter

    [Fact]
    public void CounterHashesEachElementOnce()
    {
        foreach (int n in new[] { N, 2 * N })
        {
            var tally = new Tally();
            Counter.Of(Counting(tally, Enumerable.Range(0, n).Select(i => i % 37)));
            Assert.Equal(n, tally.Hashes);
        }
    }

    [Fact]
    public void CounterAllocatesForTheDistinctValuesAndNotTheElements()
    {
        int[] small = Enumerable.Range(0, N).Select(i => i % 37).ToArray();
        int[] large = Enumerable.Range(0, 2 * N).Select(i => i % 37).ToArray();
        Assert.Equal(Alloc.Bytes(() => Counter.Of(small)), Alloc.Bytes(() => Counter.Of(large)));
    }

    // ------------------------------------------------------------ combinations and permutations

    [Fact]
    public void EachCombinationCostsOneFreshArrayOfItsSizeHoweverLongTheInput()
    {
        const int r = 5;
        long expected = 1000 * ArrayBytes(r);
        foreach (int n in new[] { 30, 60 })
        {
            using IEnumerator<int[]> items = Ascending(n).Combinations(r).GetEnumerator();
            items.MoveNext();
            long bytes = Alloc.Bytes(() =>
            {
                for (int i = 0; i < 1000; i++)
                {
                    items.MoveNext();
                    GC.KeepAlive(items.Current);
                }
            });
            Assert.Equal(expected, bytes);
        }
    }

    [Fact]
    public void EachPermutationCostsOneFreshArrayOfItsSizeHoweverLongTheInput()
    {
        const int r = 5;
        long expected = 1000 * ArrayBytes(r);
        foreach (int n in new[] { 30, 60 })
        {
            using IEnumerator<int[]> items = Ascending(n).Permutations(r).GetEnumerator();
            items.MoveNext();
            long bytes = Alloc.Bytes(() =>
            {
                for (int i = 0; i < 1000; i++)
                {
                    items.MoveNext();
                    GC.KeepAlive(items.Current);
                }
            });
            Assert.Equal(expected, bytes);
        }
    }

    // ------------------------------------------------------------ next and prev permutation

    private static (double Writes, double Compares) AveragePerStep(int n, bool next)
    {
        var tally = new Tally();
        Counted[] values = Counting(tally, Ascending(n));
        if (!next)
        {
            Array.Reverse(values);
        }

        var list = new CountingList<Counted>(values);
        long steps = 0;
        do
        {
            steps++;
        } while (next ? list.NextPermutation() : list.PrevPermutation());

        return ((double)list.Writes / steps, (double)tally.Compares / steps);
    }

    [Theory]
    [InlineData(true)]
    [InlineData(false)]
    public void APermutationStepCostsAConstantAmortizedHoweverLongTheList(bool next)
    {
        foreach (int n in new[] { 5, 6, 7, 8, 9 })
        {
            var (writes, compares) = AveragePerStep(n, next);
            // One exchange and the reversal of a tail whose average length is about 1.7.
            Assert.InRange(writes, 0, 4);
            Assert.InRange(compares, 0, 6);
        }
    }

    [Theory]
    [InlineData(true)]
    [InlineData(false)]
    public void APermutationStepCostsAtMostLinearWorkOnItsWorstCall(bool next)
    {
        foreach (int n in new[] { 16, 32, 64 })
        {
            var tally = new Tally();
            // The last step before the wrap: one pivot at the front and the whole tail reversed.
            Counted[] values = Counting(tally, next ? Enumerable.Range(0, n).Reverse() : Enumerable.Range(0, n));
            var list = new CountingList<Counted>(values);

            bool moved = next ? list.NextPermutation() : list.PrevPermutation();

            Assert.False(moved);
            Assert.InRange(list.Writes, 0, n);
            Assert.InRange(tally.Compares, 0, 2 * n);
        }
    }

    [Fact]
    public void APermutationStepAllocatesNothing()
    {
        int[] array = Ascending(64);
        IList<int> list = array;
        Assert.Equal(0, Alloc.Bytes(() => list.NextPermutation()));
        Assert.Equal(0, Alloc.Bytes(() => list.PrevPermutation()));
    }

    // ------------------------------------------------------------ minmax

    [Fact]
    public void MinMaxMakesAtMostTwoComparisonsPerElementInOnePass()
    {
        foreach (int n in new[] { 1, 2, N, 2 * N })
        {
            var ascending = new Tally();
            var source = new Once<Counted>(Counting(ascending, Ascending(n)));
            source.MinMax();
            Assert.Equal(1, source.Enumerations);
            Assert.InRange(ascending.Compares, n - 1, 2 * (n - 1));

            // Falling: each element goes in as a new minimum after one comparison.
            var falling = new Tally();
            Counting(falling, Enumerable.Range(0, n).Reverse()).MinMax();
            Assert.Equal(n - 1, falling.Compares);
        }
    }

    [Fact]
    public void MinMaxAllocatesNothingThatGrowsWithTheInput()
    {
        int[] small = Ascending(N);
        int[] large = Ascending(2 * N);
        Assert.Equal(Alloc.Bytes(() => small.MinMax()), Alloc.Bytes(() => large.MinMax()));
    }

    // ------------------------------------------------------------ strings

    [Theory]
    [InlineData(1)]
    [InlineData(32)]
    [InlineData(1024)]
    public void ReverseIsOneAllocationOfTheResultsSize(int n)
    {
        string s = new('a', n);
        Assert.Equal(StringBytes(n), Alloc.Bytes(() => s.Reverse()));
    }

    [Theory]
    [InlineData(1)]
    [InlineData(32)]
    [InlineData(1024)]
    public void WithCharAtIsOneAllocationOfTheResultsSize(int n)
    {
        string s = new('a', n);
        Assert.Equal(StringBytes(n), Alloc.Bytes(() => s.WithCharAt(n - 1, 'b')));
    }

    [Theory]
    [InlineData(32)]
    [InlineData(1024)]
    public void ReplaceFirstIsOneAllocationOfTheResultsSize(int n)
    {
        string s = new string('a', n / 2) + "XY" + new string('a', n / 2);
        Assert.Equal(StringBytes(n + 3), Alloc.Bytes(() => s.ReplaceFirst("XY", "zzzzz")));
    }

    [Fact]
    public void ReplaceFirstAllocatesNothingWithoutAMatch()
    {
        string s = new('a', 1024);
        Assert.Equal(0, Alloc.Bytes(() => s.ReplaceFirst("b", "c")));
    }

    [Theory]
    [InlineData("a", 1)]
    [InlineData("ab", 16)]
    [InlineData("abc", 1024)]
    public void RepeatIsOneAllocationOfTheResultsSize(string s, int n) =>
        Assert.Equal(StringBytes(s.Length * n), Alloc.Bytes(() => s.Repeat(n)));

    // ------------------------------------------------------------ math

    [Fact]
    public void SaturatingAndBitWidthAllocateNothing()
    {
        long sink = 0;
        Assert.Equal(0, Alloc.Bytes(() => sink += Saturating.SaturatingAdd(long.MaxValue, 1L)));
        Assert.Equal(0, Alloc.Bytes(() => sink += 10.BitWidth()));
        Assert.True(sink != 0);
    }

    // ------------------------------------------------------------ nullish

    // A number or a bool is asked whether it is zero as what it is: boxing each argument to
    // ask it was 24 bytes an argument more than the array the call itself makes.
    [Fact]
    public void OrIfFalsyOfNumbersAllocatesNothing()
    {
        // Values the compiler cannot fold into a table: a span of constants
        // is read from static data, through a helper that an unoptimized
        // caller, which a test is, pays 72 bytes for.
        long sink = 0;
        int zero = (int)(sink & 1);
        Assert.Equal(0, Alloc.Bytes(() => sink += Coalesce.OrIfFalsy(zero, zero, zero + 10)));
        Assert.Equal(0, Alloc.Bytes(() => sink += Coalesce.OrIfFalsy((long)zero, zero, zero + 10L)));
        Assert.Equal(0, Alloc.Bytes(() => sink += (long)Coalesce.OrIfFalsy((double)zero, -0.0 * (zero + 1), zero + 10.0)));
        Assert.Equal(0, Alloc.Bytes(() => sink += Coalesce.OrIfFalsy(zero != 0, zero != 0, zero == 0) ? 1 : 0));
        Assert.Equal(0, Alloc.Bytes(() => sink += Coalesce.OrIfFalsy((char)zero, (char)zero, (char)(zero + 'x'))));
        Assert.Equal(0, Alloc.Bytes(() => sink += Coalesce.OrIfNull<int?>(null, null, zero + 7) ?? 0));
        Assert.True(sink > 0);
    }
}
