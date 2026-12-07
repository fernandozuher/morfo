using System.Numerics;
using Morfo.Collections;
using Morfo.Nullish;
using Morfo.Strings;
using Xunit;

namespace Morfo.Tests;

/// One test per bug these tests found in the library, each failing before its fix.
public class RegressionTests
{
    [Fact]
    public void OrIfFalsyTakesTheZeroOfTheWiderNumericTypesAsFalsy()
    {
        // nullish.md: "any numeric type's zero".
        Assert.Equal(BigInteger.One, Coalesce.OrIfFalsy(BigInteger.Zero, BigInteger.One));
        Assert.Equal(Int128.One, Coalesce.OrIfFalsy(Int128.Zero, Int128.One));
        Assert.Equal(UInt128.One, Coalesce.OrIfFalsy(UInt128.Zero, UInt128.One));
        Assert.Equal((nint)1, Coalesce.OrIfFalsy((nint)0, (nint)1));
        Assert.Equal((nuint)1, Coalesce.OrIfFalsy((nuint)0, (nuint)1));
        Assert.Equal(Half.One, Coalesce.OrIfFalsy(Half.Zero, Half.One));
        Assert.Equal(Complex.One, Coalesce.OrIfFalsy(Complex.Zero, Complex.One));
    }

    [Fact]
    public void ALoneNullArgumentIsNullAndNotANullReference()
    {
        // C# binds a lone `null` to the params array itself, so `values` is the null here.
        Assert.Null(Coalesce.OrIfNull<string?>(null!));
        Assert.Null(Coalesce.OrIfNull<int?>(null!));
        Assert.Null(Coalesce.OrIfFalsy<string?>(null!));
        Assert.Null(Coalesce.OrIfFalsy<List<int>?>(null!));
    }

    [Fact]
    public void RepeatPastTheLongestStringThrowsOutOfMemoryAndNotOverflow()
    {
        // Fits an int, and is past the longest string the runtime can make.
        Assert.Throws<OutOfMemoryException>(() => "a".Repeat(int.MaxValue));
        Assert.Throws<OutOfMemoryException>(() => "a".Repeat(1 << 30));
        Assert.Throws<OutOfMemoryException>(() => "ab".Repeat((1 << 30) - 1));
    }

    [Theory]
    [InlineData(int.MaxValue)]
    [InlineData(1 << 30)]
    public void WindowsOfAnEnormousSizeOverAShortSequenceYieldNothing(int size)
    {
        // collections.md: n greater than the length, windows yields nothing.
        Assert.Empty(new[] { 1, 2, 3 }.Windows(size));
        Assert.Empty(Array.Empty<int>().Windows(size));
    }

    [Fact]
    public void AnEnormousCountIntoAnArrayRunsOutOfInputAndNotOutOfMemory()
    {
        // io-input.md: reading past end of input is EndOfStreamException, in C#.
        Assert.Equal(["!EndOfStreamException"], Child.Lines("1\n", "n.int:2147483647"));
        Assert.Equal(["!EndOfStreamException"], Child.Lines("1.5\n", "n.double:2147483647"));
    }

    [Fact]
    public void LineReadersSkipLinesHoldingOnlyWhitespace()
    {
        // io-input.md: every line reader skips leading whitespace before collecting.
        Assert.Equal(["1,2"], Child.Lines("   \n \t \n1 2\n", "ln.int"));
        Assert.Equal(["skipped", "3"], Child.Lines("   \n1 2\n3\n", "skipln", "int"));
        Assert.Equal(["!EndOfStreamException"], Child.Lines("   \n", "ln.int"));
        Assert.Equal(["!EndOfStreamException"], Child.Lines("   \n", "skipln"));
        Assert.Equal(["3"], Child.Lines("\t\n3\n", "ln.string"));
        // The rest of a line after a token, spaces only, is such a line.
        Assert.Equal(["5", "1,2"], Child.Lines("5 \n1 2\n", "int", "ln.int"));
    }
}
