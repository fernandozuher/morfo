using Morfo.Strings;
using Xunit;

namespace Morfo.Tests;

public class StringsTests
{
    private const string Grin = "\U0001F600";
    private const char High = '\uD83D';
    private const char Low = '\uDE00';

    // ------------------------------------------------------------ Reverse

    /// By Unicode scalar value, walking forward and prepending: not the library's walk.
    private static string ReverseByScalars(string s)
    {
        var pieces = new List<string>();
        for (int i = 0; i < s.Length;)
        {
            int length = char.IsSurrogatePair(s, i) ? 2 : 1;
            pieces.Insert(0, s.Substring(i, length));
            i += length;
        }
        return string.Concat(pieces);
    }

    [Theory]
    [InlineData("", "")]
    [InlineData("a", "a")]
    [InlineData("ab", "ba")]
    [InlineData("héllo", "olléh")]
    public void ReverseWritesTheCharactersBackwards(string input, string expected) =>
        Assert.Equal(expected, input.Reverse());

    [Fact]
    public void ReverseOnAStringBindsHereAndNotToLinq()
    {
        // The type is the assertion: LINQ's Reverse gives an IEnumerable<char>.
        string reversed = "abc".Reverse();
        Assert.Equal("cba", reversed);
    }

    [Fact]
    public void ReverseKeepsASurrogatePairWholeAndInOrder()
    {
        Assert.Equal(Grin, Grin.Reverse());
        Assert.Equal("b" + Grin + "a", ("a" + Grin + "b").Reverse());
        Assert.Equal("\U0001F601" + Grin, (Grin + "\U0001F601").Reverse());
    }

    [Fact]
    public void ReverseMovesALoneSurrogateAsTheSingleUnitItIs()
    {
        Assert.Equal("b" + High + "a", ("a" + High + "b").Reverse());
        Assert.Equal("b" + Low + "a", ("a" + Low + "b").Reverse());
        Assert.Equal(High.ToString(), High.ToString().Reverse());
        Assert.Equal(Low.ToString(), Low.ToString().Reverse());
        // A low then a high is not a pair, so each moves alone; the mirror then reads as one.
        Assert.Equal(new string([High, Low]), new string([Low, High]).Reverse());
        // A pair after a lone low.
        Assert.Equal(new string([High, Low, Low]), new string([Low, High, Low]).Reverse());
    }

    [Fact]
    public void ReverseSeparatesACombiningMarkFromItsBase()
    {
        const string decomposed = "éx";
        Assert.Equal("x́e", decomposed.Reverse());
    }

    [Fact]
    public void ReverseAgreesWithAWalkByScalarsOnRandomText()
    {
        const int seed = 20261109;
        var random = new Random(seed);
        string[] units = ["a", "é", "́", Grin, "\U0001F9E0", High.ToString(), Low.ToString(), " "];
        for (int round = 0; round < 3000; round++)
        {
            string text = string.Concat(Enumerable.Range(0, random.Next(12)).Select(_ => units[random.Next(units.Length)]));
            Assert.True(ReverseByScalars(text) == text.Reverse(), $"seed {seed}, text {Convert.ToHexString(System.Text.Encoding.Unicode.GetBytes(text))}");
        }
    }

    [Fact]
    public void ReverseOfANullStringThrowsArgumentNull() =>
        Assert.Throws<ArgumentNullException>(() => ((string)null!).Reverse());

    // ------------------------------------------------------------ WithCharAt

    [Fact]
    public void WithCharAtReplacesExactlyThatPosition()
    {
        Assert.Equal("xbc", "abc".WithCharAt(0, 'x'));
        Assert.Equal("axc", "abc".WithCharAt(1, 'x'));
        Assert.Equal("abx", "abc".WithCharAt(2, 'x'));
    }

    [Fact]
    public void WithCharAtLeavesTheOriginalAlone()
    {
        string original = new('a', 3);
        string changed = original.WithCharAt(1, 'b');
        Assert.Equal("aaa", original);
        Assert.Equal("aba", changed);
        Assert.NotSame(original, changed);
    }

    [Fact]
    public void WithCharAtCountsCharsSoAnIndexCanLandInsideASurrogatePair()
    {
        // The host's own string unit: index 1 is the low half of the pair.
        string changed = ("a" + Grin).WithCharAt(2, 'x');
        Assert.Equal(new string(['a', High, 'x']), changed);
    }

    [Theory]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    [InlineData(3)]
    [InlineData(int.MaxValue)]
    public void WithCharAtThrowsArgumentOutOfRangeOutsideTheString(int index) =>
        Assert.Throws<ArgumentOutOfRangeException>(() => "abc".WithCharAt(index, 'x'));

    [Fact]
    public void WithCharAtOnAnEmptyStringHasNoValidIndex() =>
        Assert.Throws<ArgumentOutOfRangeException>(() => "".WithCharAt(0, 'x'));

    [Fact]
    public void WithCharAtOnANullStringThrowsArgumentNull() =>
        Assert.Throws<ArgumentNullException>(() => ((string)null!).WithCharAt(0, 'x'));

    // ------------------------------------------------------------ ReplaceFirst

    [Theory]
    [InlineData("a-b-c", "-", "+", "a+b-c")]
    [InlineData("-b", "-", "+", "+b")]
    [InlineData("b-", "-", "+", "b+")]
    [InlineData("abc", "abc", "", "")]
    [InlineData("abc", "b", "", "ac")]
    [InlineData("abc", "b", "xyz", "axyzc")]
    [InlineData("aaa", "aa", "b", "ba")]
    [InlineData("aaaa", "aa", "aaa", "aaaaa")]
    public void ReplaceFirstReplacesOnlyTheFirstOccurrence(string s, string old, string nw, string expected) =>
        Assert.Equal(expected, s.ReplaceFirst(old, nw));

    [Fact]
    public void ReplaceFirstMatchesLiterallyAndNeverAsAPattern()
    {
        Assert.Equal("aXb.*c", "a.*b.*c".ReplaceFirst(".*", "X"));
        Assert.Equal("$1 b", "a b".ReplaceFirst("a", "$1"));
        Assert.Equal("abc", "abc".ReplaceFirst("a.c", "X"));
    }

    [Theory]
    [InlineData("pt-BR")]
    [InlineData("sv-SE")]
    public void ReplaceFirstMatchesByOrdinalUnderAnyCulture(string culture)
    {
        using var scope = new CultureScope(culture);
        // Each pair of spellings is equal to a culture-sensitive comparison, and not to an ordinal one.
        Assert.Equal("strasße", "strasße".ReplaceFirst("ss", "X"));
        Assert.Equal("å", "å".ReplaceFirst("å", "X"));
        Assert.Equal("a­b", "a­b".ReplaceFirst("ab", "X"));
        Assert.Equal("I", "I".ReplaceFirst("i", "X"));
    }

    [Fact]
    public void ReplaceFirstHandsBackTheReceiverWhenThereIsNoMatch()
    {
        string s = new('a', 3);
        Assert.Same(s, s.ReplaceFirst("b", "c"));
    }

    [Fact]
    public void ReplaceFirstThrowsArgumentExceptionOnAnEmptyOld()
    {
        ArgumentException thrown = Assert.ThrowsAny<ArgumentException>(() => "abc".ReplaceFirst("", "x"));
        Assert.IsNotType<ArgumentNullException>(thrown);
    }

    [Fact]
    public void ReplaceFirstThrowsArgumentNullOnAnyNull()
    {
        Assert.Throws<ArgumentNullException>(() => ((string)null!).ReplaceFirst("a", "b"));
        Assert.Throws<ArgumentNullException>(() => "abc".ReplaceFirst(null!, "b"));
        Assert.Throws<ArgumentNullException>(() => "abc".ReplaceFirst("a", null!));
    }

    // ------------------------------------------------------------ Repeat

    [Theory]
    [InlineData("ab", 0, "")]
    [InlineData("ab", 1, "ab")]
    [InlineData("ab", 3, "ababab")]
    [InlineData("a", 5, "aaaaa")]
    [InlineData("", 0, "")]
    [InlineData("", 5, "")]
    public void RepeatWritesTheStringNTimes(string s, int n, string expected) =>
        Assert.Equal(expected, s.Repeat(n));

    [Fact]
    public void RepeatKeepsASurrogatePairWhole() =>
        Assert.Equal(Grin + Grin, Grin.Repeat(2));

    [Theory]
    [InlineData(-1)]
    [InlineData(int.MinValue)]
    public void RepeatThrowsArgumentOutOfRangeOnANegativeCount(int n)
    {
        Assert.Throws<ArgumentOutOfRangeException>(() => "ab".Repeat(n));
        Assert.Throws<ArgumentOutOfRangeException>(() => "".Repeat(n));
    }

    [Fact]
    public void RepeatOfTheEmptyStringIsEmptyHoweverEnormousTheCount() =>
        Assert.Equal("", "".Repeat(int.MaxValue));

    [Fact]
    public void RepeatPastTheLengthOfAStringThrowsOutOfMemory()
    {
        // The size of the product overflows an int here, before any memory is asked for.
        Assert.Throws<OutOfMemoryException>(() => "ab".Repeat(int.MaxValue));
        Assert.Throws<OutOfMemoryException>(() => "abcd".Repeat(1 << 30));
    }

    [Fact]
    public void RepeatOfANullStringThrowsArgumentNull() =>
        Assert.Throws<ArgumentNullException>(() => ((string)null!).Repeat(1));
}
