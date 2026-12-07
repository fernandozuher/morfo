using Xunit;

namespace Morfo.Tests;

/// Reader through a real process: it captures Console.In once, so Console.SetIn is no seam
/// (io-input.md). A .NET child is slow, so each test is one process over a group of cases.
public class ReaderTests
{
    private const string Eof = "!EndOfStreamException";
    private const string Format = "!FormatException";

    [Fact]
    public void ReadParsesEveryPrimitiveAndAnythingElseThatIsParsable()
    {
        string[] lines = Child.Lines(
            "42 -7 123 200 -3 4000000000 18446744073709551615 65535 1.5 2.5 3.25 true z hello 123456789012345678901234567890",
            "culture:invariant", "int", "long", "short", "byte", "sbyte", "uint", "ulong", "ushort",
            "float", "double", "decimal", "bool", "char", "string", "bigint");
        Assert.Equal(
            ["42", "-7", "123", "200", "-3", "4000000000", "18446744073709551615", "65535",
             "1.5", "2.5", "3.25", "True", "z", "hello", "123456789012345678901234567890"],
            lines);
    }

    [Fact]
    public void ValuesThatFillTheTypeComeBackExactly()
    {
        string[] lines = Child.Lines(
            "2147483647 -2147483648 9223372036854775807 -9223372036854775808 32767 -32768 255 -128 127 0 1.7976931348623157E+308 5E-324",
            "culture:invariant", "int", "int", "long", "long", "short", "short", "byte", "sbyte", "sbyte", "byte", "double", "double");
        Assert.Equal(
            ["2147483647", "-2147483648", "9223372036854775807", "-9223372036854775808", "32767", "-32768",
             "255", "-128", "127", "0", "1.7976931348623157E+308", "5E-324"],
            lines);
    }

    [Fact]
    public void EveryTupleArityReadsItsTokensInDeclarationOrder()
    {
        string[] lines = Child.Lines(
            "1 a  2 b 3  4 c 5 6.5\n 7 d 8 9.5 true\n10 e 11 12.5 false q\n13 f 14 15.5 true r 16.25\n17 g 18 19.5 false s 20.75 -21\n",
            "culture:invariant", "tuple:2", "tuple:3", "tuple:4", "tuple:5", "tuple:6", "tuple:7", "tuple:8");
        Assert.Equal(
            ["1|a", "2|b|3", "4|c|5|6.5", "7|d|8|9.5|True", "10|e|11|12.5|False|q",
             "13|f|14|15.5|True|r|16.25", "17|g|18|19.5|False|s|20.75|-21"],
            lines);
    }

    [Fact]
    public void ReadOfAnArrayTakesExactlyNTokensAcrossLines()
    {
        string[] lines = Child.Lines("1 2\n3 4 5\n6.5\n7\nx y\n", "culture:invariant", "n.int:3", "n.long:2", "n.double:2", "n.string:2");
        Assert.Equal(["1,2,3", "4,5", "6.5,7", "x,y"], lines);
    }

    [Fact]
    public void ReadIntoACollectionFillsAnyWithAParameterlessConstructorAndAdd()
    {
        string[] lines = Child.Lines("3 1 3 2\n2 1 1\nb a b\n9 8\n", "c.list:4", "c.set:3", "c.sorted:3", "c.linked:2");
        Assert.Equal(["3,1,3,2", "1,2", "a,b", "9,8"], lines);
    }

    [Fact]
    public void ReadLnSplitsOneLineOverEachElementType()
    {
        string[] lines = Child.Lines("1 2\t3\n-4  5\n1.5 2.5\na b\ntrue False\n", "culture:invariant", "ln.int", "ln.long", "ln.double", "ln.string", "ln.bool");
        Assert.Equal(["1,2,3", "-4,5", "1.5,2.5", "a,b", "True,False"], lines);
    }

    [Fact]
    public void ReadLnIntoACollectionFillsAnyWithAParameterlessConstructorAndAdd()
    {
        string[] lines = Child.Lines("3 1 3\n2 1 1\nb a b\n9 8\n", "lc.list", "lc.set", "lc.sorted", "lc.linked");
        Assert.Equal(["3,1,3", "1,2", "a,b", "9,8"], lines);
    }

    [Fact]
    public void ReadsAndLineReadsShareOneCursor()
    {
        string[] lines = Child.Lines("5 7 8\n9\n10 11\n", "int", "ln.int", "ln.int", "int", "ln.int");
        // The first read leaves the rest of its line for the line reader after it.
        Assert.Equal(["5", "7,8", "9", "10", "11"], lines);
    }

    [Fact]
    public void BlankLinesAreSkippedByEveryLineReader()
    {
        string[] lines = Child.Lines("\n\n1 2\n\n3\n\n4\n", "ln.int", "skipln", "lc.list");
        Assert.Equal(["1,2", "skipped", "4"], lines);
    }

    [Fact]
    public void SkipDiscardsTokensAndLines()
    {
        string[] lines = Child.Lines("a b c d\ne f\ng\nh\n", "skip", "skip:2", "string", "skipln", "string", "skip:0", "string");
        // After "d" the rest of its line is blank, so skipln takes the next line, "e f".
        Assert.Equal(["skipped", "skipped", "d", "skipped", "g", "skipped", "h"], lines);
    }

    [Fact]
    public void AnyUnicodeWhitespaceDelimitsAToken()
    {
        string[] lines = Child.Lines("a b c\nd e\n", "string", "string", "string", "ln.string");
        Assert.Equal(["a", "b", "c", "d,e"], lines);
    }

    [Fact]
    public void ANonNumericTokenThrowsFormatExceptionAndIsConsumed()
    {
        string[] lines = Child.Lines(
            "abc 1.5 maybe xy 12\n1 x 3\n4\n1 x 3\n4 z\n",
            "int", "int", "bool", "char", "byte", "n.int:3", "int", "ln.int", "ln.int", "ln.string");
        // A bad token in a batch is consumed and the rest stays; a bad line is consumed whole.
        Assert.Equal([Format, Format, Format, Format, "12", Format, "3", "4", Format, "4,z"], lines);
    }

    [Fact]
    public void ATokenOutOfTheTypesRangeIsAnErrorAndNeverAWrappedValue()
    {
        string[] lines = Child.Lines("2147483648 -2147483649 256 -1 9223372036854775808\n", "int", "int", "byte", "byte", "long");
        Assert.Equal(5, lines.Length);
        foreach (string line in lines)
        {
            Assert.Contains(line, new[] { Format, "!OverflowException" });
        }
    }

    [Fact]
    public void ReadingPastTheEndThrowsEndOfStreamFromEveryReader()
    {
        string[] lines = Child.Lines(
            "",
            "int", "long", "string", "bool", "double", "skip", "skip:1", "skipln",
            "ln.int", "ln.string", "lc.list", "lc.set", "n.int:1", "n.string:1", "c.list:1", "c.set:1",
            "tuple:2", "tuple:3", "tuple:4", "tuple:5", "tuple:6", "tuple:7", "tuple:8");
        Assert.Equal(23, lines.Length);
        Assert.All(lines, line => Assert.Equal(Eof, line));
    }

    [Fact]
    public void RunningOutPartWayThroughAReadThrowsEndOfStream()
    {
        Assert.Equal(["1,2,3", Eof], Child.Lines("1 2 3", "n.int:3", "n.int:1"));
        Assert.Equal([Eof], Child.Lines("1 2", "n.int:3"));
        Assert.Equal([Eof], Child.Lines("1 2", "c.list:3"));
        Assert.Equal([Eof], Child.Lines("1 2", "skip:3"));
        Assert.Equal([Eof], Child.Lines("1 a", "tuple:3"));
    }

    [Fact]
    public void AnInputOfOnlyWhitespaceHasNoToken()
    {
        Assert.Equal([Eof, Eof], Child.Lines("  \t\n \n", "int", "ln.int"));
    }

    [Fact]
    public void AZeroCountReadsNothing()
    {
        string[] lines = Child.Lines("7\n", "n.int:0", "c.list:0", "skip:0", "int");
        Assert.Equal(["", "", "skipped", "7"], lines);
    }

    [Fact]
    public void ANegativeCountConsumesNoToken()
    {
        string[] lines = Child.Lines("7\n", "n.int:-1", "c.list:-1", "skip:-1", "int");
        Assert.Equal(4, lines.Length);
        // What each answers is a question for the author; none of them may read the input.
        Assert.Equal("7", lines[^1]);
    }

    [Fact]
    public void AnEnormousCountIntoACollectionOrASkipRunsOutOfInputAndNotOutOfMemory()
    {
        string[] lines = Child.Lines("1\n", "c.list:2147483647", "skip:2147483647");
        Assert.Equal([Eof, Eof], lines);
    }

    [Fact]
    public void AVeryLongTokenOrLineComesThroughWhole()
    {
        string longToken = new('x', 4_000_000);
        string longLine = string.Join(' ', Enumerable.Repeat("7", 1_000_000));
        string[] lines = Child.Lines(longToken + "\n" + longLine + "\n", "len.string", "len.ln.int");
        Assert.Equal(["4000000", "1000000"], lines);
    }

    [Fact]
    public void AVeryLongRunOfDigitsIsAnErrorAndNotACrash()
    {
        string[] lines = Child.Lines(new string('9', 1_000_000) + " 5\n", "int", "int");
        Assert.Contains(lines[0], new[] { Format, "!OverflowException" });
        Assert.Equal("5", lines[1]);
    }

    [Theory]
    [InlineData("pt-BR")]
    [InlineData("sv-SE")]
    public void ReadsParseTheSameUnderAnyCulture(string culture)
    {
        string[] lines = Child.Lines(
            "1.5 2.5 3.25\n4.5 5.5\n6.5 7.5\n8 a 9 10.5\n-5 -1.5\n",
            $"culture:{culture}", "double", "float", "decimal", "n.double:2", "ln.double", "tuple:4", "int", "double");
        Assert.Equal(["1.5", "2.5", "3.25", "4.5,5.5", "6.5,7.5", "8|a|9|10.5", "-5", "-1.5"], lines);
    }

    [Fact]
    public void TheCommaOfACultureIsNotADecimalSeparator()
    {
        // It was a group separator: double.Parse took "1,5" for 15.
        string[] lines = Child.Lines("1,5 1,000\n", "culture:pt-BR", "double", "double");
        Assert.Equal([Format, Format], lines);
    }

    [Fact]
    public void TheMinusSignOfACultureIsNotASign()
    {
        string[] lines = Child.Lines("−5\n", "culture:sv-SE", "int");
        Assert.Equal([Format], lines);
    }

    // A line is one string, and a token is read where it lies in it: what a
    // number costs is its place in the result, and a string token the string.
    [Fact]
    public void ATokenCostsNoStringOfItsOwnUnlessItIsOne()
    {
        const int tokens = 20_000;
        const string token = "1234567";
        string line = string.Join(' ', Enumerable.Repeat(token, 1000)) + "\n";
        string lines = string.Concat(Enumerable.Repeat(line, tokens / 1000));
        string column = string.Concat(Enumerable.Repeat(token + "\n", tokens));

        // The first read pays for what is made once.
        long[] bytes = Child.Lines(
            "1 2\n" + lines + lines + lines + column,
            "long", "ln.long", $"bytes.n.long:{tokens}", $"bytes.skip:{tokens}", $"bytes.n.string:{tokens}", $"bytes.n.long:{tokens}")
            .Skip(2).Select(long.Parse).ToArray();

        // Two bytes a character of the line, and eight for the long.
        long lineBytes = 2 * (token.Length + 1);
        Assert.InRange(bytes[0], 8 * tokens, (lineBytes + 8 + 16) * tokens);
        Assert.InRange(bytes[1], 0, (lineBytes + 8) * tokens);
        // A string of seven characters is 40 bytes, and its reference eight.
        Assert.InRange(bytes[2], 48 * tokens, (lineBytes + 48 + 16) * tokens);
        // One to a line, the line is a string for each.
        Assert.InRange(bytes[3], 8 * tokens, (40 + 8 + 16) * tokens);
    }

    [Fact]
    public void ATokenThatArrivesInTwoWritesIsOneToken()
    {
        string[] lines = Child.LinesInChunks(["12", "34 5\n"], TimeSpan.FromMilliseconds(300), "int", "int");
        Assert.Equal(["1234", "5"], lines);
    }

    [Fact]
    public void ALineThatArrivesInTwoWritesIsOneLine()
    {
        string[] lines = Child.LinesInChunks(["1 2", " 3\n"], TimeSpan.FromMilliseconds(300), "ln.int");
        Assert.Equal(["1,2,3"], lines);
    }
}
