using System.Collections.Immutable;
using System.Numerics;
using Morfo.Nullish;
using Xunit;

namespace Morfo.Tests;

public class NullishTests
{
    // ------------------------------------------------------------ OrIfNull

    [Fact]
    public void OrIfNullOnStringsTakesTheFirstThatIsNotNull()
    {
        Assert.Equal("", Coalesce.OrIfNull<string?>(null, "", "hi"));
        Assert.Equal("hi", Coalesce.OrIfNull<string?>(null, null, "hi"));
        Assert.Equal("a", Coalesce.OrIfNull<string?>("a", "b"));
    }

    [Fact]
    public void OrIfNullOnNullableValueTypesKeepsAZeroAndAFalse()
    {
        Assert.Equal(0, Coalesce.OrIfNull<int?>(null, 0, 10));
        Assert.Equal(42, Coalesce.OrIfNull<int?>(null, null, 42));
        Assert.False(Coalesce.OrIfNull<bool?>(null, false, true));
        Assert.Equal(0m, Coalesce.OrIfNull<decimal?>(null, 0m, 1m));
        Assert.Equal(double.NaN, Coalesce.OrIfNull<double?>(null, double.NaN, 1.0));
    }

    [Fact]
    public void OrIfNullOnACollectionKeepsAnEmptyOneAndHandsBackTheSameObject()
    {
        var empty = new List<int>();
        Assert.Same(empty, Coalesce.OrIfNull<List<int>?>(null, empty, [1]));
    }

    [Fact]
    public void OrIfNullOnAValueTypeTakesTheFirstArgument()
    {
        Assert.Equal(0, Coalesce.OrIfNull(0, 10));
        Assert.Equal(7, Coalesce.OrIfNull(7, 10));
    }

    [Fact]
    public void OrIfNullOfOnlyNullsIsNull()
    {
        Assert.Null(Coalesce.OrIfNull<string?>(null, null));
        Assert.Null(Coalesce.OrIfNull<int?>(null, null, null));
    }

    [Fact]
    public void OrIfNullWithNoArgumentsIsTheEmptyAnswer()
    {
        Assert.Null(Coalesce.OrIfNull<string>());
        Assert.Null(Coalesce.OrIfNull<int?>());
        Assert.Equal(0, Coalesce.OrIfNull<int>());
    }

    // ------------------------------------------------------------ OrIfFalsy: the falsy set

    private static void FalsyThenFallback<T>(T falsy, T fallback) =>
        Assert.Equal(fallback, Coalesce.OrIfFalsy(falsy, fallback));

    private static void TruthyKept<T>(T truthy, T fallback) =>
        Assert.Equal(truthy, Coalesce.OrIfFalsy(truthy, fallback));

    [Fact]
    public void OrIfFalsyTakesTheZeroOfEveryNumericTypeAsFalsy()
    {
        FalsyThenFallback<byte>(0, 1);
        FalsyThenFallback<sbyte>(0, 1);
        FalsyThenFallback<short>(0, 1);
        FalsyThenFallback<ushort>(0, 1);
        FalsyThenFallback(0, 1);
        FalsyThenFallback(0u, 1u);
        FalsyThenFallback(0L, 1L);
        FalsyThenFallback(0UL, 1UL);
        FalsyThenFallback(0f, 1f);
        FalsyThenFallback(-0f, 1f);
        FalsyThenFallback(0d, 1d);
        FalsyThenFallback(-0d, 1d);
        FalsyThenFallback(0m, 1m);
        FalsyThenFallback(0.00m, 1m);
    }

    [Fact]
    public void OrIfFalsyKeepsANonZeroOfEveryNumericType()
    {
        TruthyKept<byte>(2, 1);
        TruthyKept<sbyte>(-2, 1);
        TruthyKept<short>(-2, 1);
        TruthyKept<ushort>(2, 1);
        TruthyKept(-2, 1);
        TruthyKept(2u, 1u);
        TruthyKept(-2L, 1L);
        TruthyKept(2UL, 1UL);
        TruthyKept(0.5f, 1f);
        TruthyKept(-0.5d, 1d);
        TruthyKept(0.01m, 1m);
        TruthyKept(new BigInteger(2), BigInteger.One);
        TruthyKept((Int128)(-2), Int128.One);
        TruthyKept((UInt128)2, UInt128.One);
        TruthyKept((nint)2, (nint)1);
        TruthyKept((nuint)2, (nuint)1);
        TruthyKept((Half)0.5f, Half.One);
        TruthyKept(new Complex(0, 1), Complex.One);
    }

    [Fact]
    public void NaNIsTruthy()
    {
        Assert.True(double.IsNaN(Coalesce.OrIfFalsy(double.NaN, 1d)));
        Assert.True(float.IsNaN(Coalesce.OrIfFalsy(float.NaN, 1f)));
        Assert.True(Half.IsNaN(Coalesce.OrIfFalsy(Half.NaN, Half.One)));
        double? nullableNaN = double.NaN;
        Assert.True(double.IsNaN(Coalesce.OrIfFalsy<double?>(nullableNaN, 1d)!.Value));
    }

    [Fact]
    public void AnInfinityIsTruthy() =>
        TruthyKept(double.PositiveInfinity, 1d);

    [Fact]
    public void OrIfFalsyOnBooleans()
    {
        Assert.True(Coalesce.OrIfFalsy(false, true));
        Assert.False(Coalesce.OrIfFalsy(false, false));
        Assert.True(Coalesce.OrIfFalsy(true, false));
    }

    [Fact]
    public void OrIfFalsyOnStrings()
    {
        Assert.Equal("default", Coalesce.OrIfFalsy("", "default"));
        Assert.Equal(" ", Coalesce.OrIfFalsy(" ", "default"));
        Assert.Equal("default", Coalesce.OrIfFalsy<string?>(null, "default"));
        Assert.Equal("0", Coalesce.OrIfFalsy("0", "default"));
    }

    [Fact]
    public void OrIfFalsyOnNullableValueTypes()
    {
        Assert.Equal(5, Coalesce.OrIfFalsy<int?>(null, 5));
        Assert.Equal(5, Coalesce.OrIfFalsy<int?>(0, 5));
        Assert.Equal(3, Coalesce.OrIfFalsy<int?>(3, 5));
        Assert.Equal(5m, Coalesce.OrIfFalsy<decimal?>(0.0m, 5m));
        Assert.True(Coalesce.OrIfFalsy<bool?>(false, true));
    }

    public static TheoryData<object> EmptyCollections() =>
    [
        Array.Empty<int>(),
        new List<int>(),
        new HashSet<int>(),
        new SortedSet<int>(),
        new Dictionary<int, int>(),
        new SortedDictionary<int, int>(),
        new Queue<int>(),
        new Stack<int>(),
        new LinkedList<int>(),
        ImmutableArray<int>.Empty,
        ImmutableList<int>.Empty,
        new int[0, 0],
        new System.Collections.ArrayList(),
    ];

    [Theory]
    [MemberData(nameof(EmptyCollections))]
    public void AnEmptyCollectionOfAnyKindIsFalsy(object empty)
    {
        object fallback = new();
        Assert.Same(fallback, Coalesce.OrIfFalsy(empty, fallback));
    }

    public static TheoryData<object> PopulatedCollections() =>
    [
        new[] { 0 },
        new List<int> { 0 },
        new HashSet<int> { 0 },
        new SortedSet<int> { 0 },
        new Dictionary<int, int> { [0] = 0 },
        new SortedDictionary<int, int> { [0] = 0 },
        new Queue<int>(new[] { 0 }),
        new Stack<int>(new[] { 0 }),
        new LinkedList<int>(new[] { 0 }),
        ImmutableList.Create(0),
    ];

    [Theory]
    [MemberData(nameof(PopulatedCollections))]
    public void APopulatedCollectionIsTruthyEvenHoldingOnlyAFalsyValue(object populated) =>
        Assert.Same(populated, Coalesce.OrIfFalsy(populated, new object()));

    [Fact]
    public void AnEmptyLazySequenceIsFalsyAndAPopulatedOneTruthy()
    {
        IEnumerable<int> Empty()
        {
            yield break;
        }

        IEnumerable<int> Populated()
        {
            yield return 0;
        }

        IEnumerable<int> fallback = new[] { 1 };
        Assert.Same(fallback, Coalesce.OrIfFalsy(Empty(), fallback));
        IEnumerable<int> populated = Populated();
        Assert.Same(populated, Coalesce.OrIfFalsy(populated, fallback));
    }

    [Fact]
    public void AskingALazySequenceAdvancesItBySingleElementAndClosesIt()
    {
        var source = new Once<int>(Sources.Naturals());
        IEnumerable<int> asEnumerable = source;
        Assert.Same(asEnumerable, Coalesce.OrIfFalsy(asEnumerable, new[] { 1 }));
        Assert.Equal(1, source.MoveNexts);
        Assert.Equal(1, source.Disposes);
    }

    public static TheoryData<object> OtherValues() =>
    [
        new object(),
        default(DateTime),
        Guid.Empty,
        TimeSpan.Zero,
    ];

    [Theory]
    [MemberData(nameof(OtherValues))]
    public void ValueOutsideTheTableIsTruthyEvenItsTypesDefault(object value) =>
        Assert.Same(value, Coalesce.OrIfFalsy(value, new object()));

    // ------------------------------------------------------------ OrIfFalsy: which is returned

    [Fact]
    public void OrIfFalsyReturnsTheFirstTruthy() =>
        Assert.Equal(3, Coalesce.OrIfFalsy(0, 0, 3, 4));

    [Fact]
    public void OrIfFalsyOfOnlyFalsyValuesIsTheLastOfThemNotADefault()
    {
        var first = new List<int>();
        var last = new List<int>();
        Assert.Same(last, Coalesce.OrIfFalsy(first, last));
        Assert.Equal("", Coalesce.OrIfFalsy<string?>(null, ""));
        Assert.Null(Coalesce.OrIfFalsy<string?>("", null));
    }

    // A char is a number of the language: NUL is its zero, as 0 is an int's.
    [Fact]
    public void ANulCharacterIsFalsy()
    {
        Assert.Equal('x', Coalesce.OrIfFalsy('\0', 'x'));
        Assert.Equal('a', Coalesce.OrIfFalsy('a', 'x'));
        Assert.Equal(' ', Coalesce.OrIfFalsy(' ', 'x'));
        Assert.Equal('0', Coalesce.OrIfFalsy('0', 'x'));
        Assert.Equal((object)'x', Coalesce.OrIfFalsy<object>('\0', 'x'));
        Assert.Equal('\0', Coalesce.OrIfFalsy('\0', '\0'));
    }

    // An array is still one argument list, and a lone null no arguments.
    [Fact]
    public void AnArrayOrALoneNullIsTheArgumentList()
    {
        int[] values = [0, 0, 5];
        Assert.Equal(5, Coalesce.OrIfFalsy(values));
        Assert.Null(Coalesce.OrIfFalsy<string?>(null));
        Assert.Null(Coalesce.OrIfNull<string?>(null));
        string?[] names = [null, "a"];
        Assert.Equal("a", Coalesce.OrIfNull(names));
    }

    [Fact]
    public void OrIfFalsyWithNoArgumentsIsTheEmptyAnswer()
    {
        Assert.Equal(0, Coalesce.OrIfFalsy<int>());
        Assert.Null(Coalesce.OrIfFalsy<string>());
    }

    [Fact]
    public void OrIfFalsyReturnsALoneArgumentWhateverItIs()
    {
        Assert.Equal(0, Coalesce.OrIfFalsy(0));
        Assert.Equal(7, Coalesce.OrIfFalsy(7));
    }
}
