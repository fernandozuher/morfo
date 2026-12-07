using Xunit;

namespace Morfo.Tests;

/// What a numeric token may be (docs/modules/io-input.md): for an integer an optional sign and
/// decimal digits, and no '-' for an unsigned type; for a floating-point type decimal digits with an
/// optional fraction and exponent, or inf, infinity or nan in any case. Left to T.Parse a double
/// took "1,5" for 15 and "1e400" for an infinity, a decimal took "5-" for -5 and refused "1e3", and
/// "inf", which C, C++ and Rust print, was not read.
public class NumericTokenTests
{
    private const string Format = "!FormatException";
    private const string Overflow = "!OverflowException";

    /// One child for the tokens, each read by the same operation under a comma culture. A refused
    /// token is consumed, and the next one is read.
    private static string[] Read(string op, params string[] tokens) =>
        Child.Lines(string.Join(' ', tokens) + "\n", ["culture:pt-BR", .. Enumerable.Repeat(op, tokens.Length)]);

    private static void Refused(string op, params string[] tokens) =>
        Assert.Equal(Enumerable.Repeat(Format, tokens.Length), Read(op, tokens));

    [Fact]
    public void AnIntegerIsASignAndDecimalDigits()
    {
        Assert.Equal(["10", "5", "-5", "0", "10", "8", "2147483647"], Read("int", "10", "+5", "-5", "-0", "010", "08", "2147483647"));
        string[] refused =
        [
            "0x10", "0b11", "0o17", "1_000", "1e3", "12abc", "5.0", "--5", "+-5", "+", "-", "1,5", "1,000", "٣", "(5)", "5-",
        ];
        Refused("int", refused);
        Refused("long", refused);
        Refused("bigint", refused);
        Assert.Equal(["5", "10", "-99999999999999999999999"], Read("bigint", "+5", "010", "-99999999999999999999999"));
        Assert.Equal([Overflow, Overflow], Read("int", "2147483648", "-2147483649"));
    }

    [Fact]
    public void AnUnsignedTypeTakesNoMinus()
    {
        Assert.Equal(["4294967295", "5", "10"], Read("uint", "4294967295", "+5", "010"));
        Refused("uint", "-1", "-0", "++5");
        Refused("ulong", "-5", "-0");
        Refused("byte", "-0", "-1");
        Assert.Equal([Overflow, Overflow], Read("uint", "4294967296", "99999999999999999999"));
    }

    [Theory]
    [InlineData("double")]
    [InlineData("float")]
    public void AFloatingPointTokenIsDecimal(string op)
    {
        Assert.Equal(
            ["1.5", "1.5", "-1.5", "0.5", "5", "5", "1000", "1000", "0.05", "10.5", "0.01", "-0"],
            Read(op, "1.5", "+1.5", "-1.5", ".5", "5.", "5", "1e3", "1E+3", "+.5e-1", "010.50", "1e-2", "-0"));
        Refused(
            op, "0x10", "0x1p3", "1p3", "1e", "1e+", "e5", ".", "+", "-", "+.", "1_000.5", "1,5", "1,000", "1.5f", "1d", "1.5abc", "1.5.2",
            "--1", "١.٥", "(1.5)", "1.5-", "∞");
    }

    [Theory]
    [InlineData("double")]
    [InlineData("float")]
    [InlineData("half")]
    public void InfInfinityAndNanInAnyCase(string op)
    {
        Assert.Equal(Enumerable.Repeat("Infinity", 6), Read(op, "inf", "Infinity", "+Inf", "INF", "infinity", "+INFINITY"));
        Assert.Equal(Enumerable.Repeat("-Infinity", 3), Read(op, "-inf", "-Infinity", "-INF"));
        Assert.Equal(Enumerable.Repeat("NaN", 5), Read(op, "nan", "NaN", "NAN", "+nan", "-nan"));
        Refused(op, "nan(abc)", "nan()", "nanx", "na", "in", "infinit", "infinityx", "i", "n", "++inf", "inf.", "1inf");
    }

    /// A number past the largest value is out of range, as an integer is; one under the smallest
    /// rounds to a subnormal or to zero.
    [Fact]
    public void ANumberPastTheLargestIsRefusedAndUnderTheSmallestRounds()
    {
        Assert.Equal([Overflow, Overflow, Overflow], Read("double", "1e400", "-1e400", "1.8e308"));
        Assert.Equal(
            ["0", "-0", "5E-324", "2E-310", "1.7976931348623157E+308", "5E-324"],
            Read("double", "1e-400", "-1e-400", "5e-324", "2e-310", "1.7976931348623157e308", "0." + new string('0', 323) + "5"));
        Assert.Equal([Overflow, Overflow, "0", "1E-45", "3.4028235E+38"], Read("float", "1e39", "-3.5e38", "1e-46", "1e-45", "3.4028235e38"));
        Assert.Equal([Overflow, "65500", "0.5"], Read("half", "1e5", "65504", ".5"));
    }

    /// A decimal has the same digits and no word: it holds no infinity and no NaN.
    [Fact]
    public void ADecimalFollowsTheSameDigits()
    {
        Assert.Equal(["1.5", "0.5", "5", "1000", "-0.05", "10.50"], Read("decimal", "1.5", ".5", "5.", "1e3", "-.5e-1", "010.50"));
        Refused("decimal", "1,5", "1,000", "5-", "(5)", "0x10", "inf", "nan", "Infinity", "1_000", "1e");
        Assert.Equal([Overflow], Read("decimal", "1e400"));
    }

    [Fact]
    public void ATypeThatIsNotANumberIsParsedAsBefore()
    {
        Assert.Equal(["7", "0x10", "True", "1,5"], Child.Lines("7 0x10 true 1,5\n", "culture:pt-BR", "char", "string", "bool", "string"));
    }
}
