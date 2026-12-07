using System.Globalization;
using System.Numerics;
using System.Runtime.CompilerServices;

namespace Morfo.IO;

/// <summary>
/// Parses one token as <typeparamref name="T"/>. A number has a grammar of
/// morfo's own, the same in every port (docs/modules/io-input.md), and the
/// token is held to it before <c>T.Parse</c> sees it:
/// <list type="bullet">
/// <item>an integer is an optional sign and decimal digits, and an unsigned
/// type takes no <c>-</c>;</item>
/// <item>a floating-point type is decimal digits with an optional fraction
/// and exponent, or <c>inf</c>, <c>infinity</c> or <c>nan</c> in any
/// case.</item>
/// </list>
/// Left alone, <c>T.Parse</c> took <c>1,5</c> for 15 as a <c>double</c>, a
/// group separator being allowed there, <c>5-</c> for -5 as a
/// <c>decimal</c>, and <c>1e400</c> for an infinity, and did not read the
/// <c>inf</c> that other ports print. Any other <typeparamref name="T"/> is
/// parsed as before.
/// </summary>
internal static class NumberToken<T> where T : IParsable<T>
{
    private enum Grammar
    {
        None,
        Signed,
        Unsigned,
        Floating,
    }

    // Decided once for each T. A char is an unsigned binary integer to .NET
    // and one character to a reader.
    private static readonly Grammar Kind =
        typeof(T) == typeof(char) ? Grammar.None
        : !Implements(typeof(IBinaryInteger<>)) ? (Implements(typeof(IFloatingPoint<>)) ? Grammar.Floating : Grammar.None)
        : Implements(typeof(IUnsignedNumber<>)) ? Grammar.Unsigned
        : Grammar.Signed;

    private static bool Implements(Type definition) =>
        typeof(T).GetInterfaces().Any(i => i.IsGenericType && i.GetGenericTypeDefinition() == definition);

    // A token still in its line. The commonest numbers are read from there;
    // whatever is not one of them, or is not plainly a number, becomes a
    // string and is read, or refused, as any other token is.
    //
    // Compiled in full at its first call, as the tokenizer is: a program
    // that reads its input and ends is over before the runtime would have
    // recompiled what it runs most.
    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    internal static T Parse(ReadOnlySpan<char> token)
    {
        if (typeof(T) == typeof(int) && NumberGrammar.IsInteger(token, minus: true))
            return (T)(object)int.Parse(token, CultureInfo.InvariantCulture);
        if (typeof(T) == typeof(long) && NumberGrammar.IsInteger(token, minus: true))
            return (T)(object)long.Parse(token, CultureInfo.InvariantCulture);
        if (typeof(T) == typeof(double) && NumberGrammar.IsDecimal(token))
        {
            double value = double.Parse(token, CultureInfo.InvariantCulture);
            if (!double.IsInfinity(value))
                return (T)(object)value;
        }
        return Parse(token.ToString());
    }

    internal static T Parse(string token)
    {
        switch (Kind)
        {
            case Grammar.Signed when !NumberGrammar.IsInteger(token, minus: true):
            case Grammar.Unsigned when !NumberGrammar.IsInteger(token, minus: false):
                throw NotANumber(token);
            case Grammar.Floating:
                return Floating(token);
            default:
                return T.Parse(token, CultureInfo.InvariantCulture);
        }
    }

    private static T Floating(string token)
    {
        string? word = NumberGrammar.Word(token);
        if (word is not null)
            return T.Parse(word, CultureInfo.InvariantCulture);
        if (!NumberGrammar.IsDecimal(token))
            throw NotANumber(token);

        // decimal.Parse takes no exponent unless asked, and holds no infinity:
        // past its range it throws by itself.
        if (typeof(T) == typeof(decimal))
            return (T)(object)decimal.Parse(token, NumberStyles.Float, CultureInfo.InvariantCulture);

        T value = T.Parse(token, CultureInfo.InvariantCulture);
        bool infinite = value switch
        {
            double x => double.IsInfinity(x),
            float x => float.IsInfinity(x),
            Half x => Half.IsInfinity(x),
            _ => false,
        };
        // A number past the largest value, as an integer past its own: .NET
        // answers an infinity there, which is not what the token says.
        if (infinite)
            throw new OverflowException($"Value was either too large or too small for a {typeof(T).Name}.");
        return value;
    }

    private static FormatException NotANumber(string token) =>
        new($"The input string '{token}' was not in a correct format.");
}

/// <summary>The grammar itself, apart from any type.</summary>
internal static class NumberGrammar
{
    /// <summary><c>[+-]? digits</c>, the <c>-</c> only where a type has one.</summary>
    internal static bool IsInteger(ReadOnlySpan<char> token, bool minus)
    {
        if (token.Length > 0 && (token[0] == '+' || (minus && token[0] == '-')))
            token = token[1..];
        return token.Length > 0 && Digits(ref token) > 0 && token.IsEmpty;
    }

    /// <summary>
    /// <c>[+-]? ( digits [ . [digits] ] | . digits ) ( [eE] [+-]? digits )?</c>
    /// </summary>
    internal static bool IsDecimal(ReadOnlySpan<char> token)
    {
        SkipSign(ref token);
        int inTheNumber = Digits(ref token);
        if (token.Length > 0 && token[0] == '.')
        {
            token = token[1..];
            inTheNumber += Digits(ref token);
        }
        if (inTheNumber == 0)
            return false;
        if (token.Length > 0 && (token[0] == 'e' || token[0] == 'E'))
        {
            token = token[1..];
            SkipSign(ref token);
            if (Digits(ref token) == 0)
                return false;
        }
        return token.IsEmpty;
    }

    /// <summary>
    /// For <c>inf</c>, <c>infinity</c> or <c>nan</c> in any case, after an
    /// optional sign: the spelling the invariant culture parses. Null for
    /// any other token.
    /// </summary>
    internal static string? Word(ReadOnlySpan<char> token)
    {
        bool negative = token.Length > 0 && token[0] == '-';
        SkipSign(ref token);
        if (token.Equals("nan", StringComparison.OrdinalIgnoreCase))
            return "NaN";
        if (token.Equals("inf", StringComparison.OrdinalIgnoreCase) || token.Equals("infinity", StringComparison.OrdinalIgnoreCase))
            return negative ? "-Infinity" : "Infinity";
        return null;
    }

    private static void SkipSign(ref ReadOnlySpan<char> token)
    {
        if (token.Length > 0 && (token[0] == '+' || token[0] == '-'))
            token = token[1..];
    }

    private static int Digits(ref ReadOnlySpan<char> token)
    {
        int count = 0;
        while (count < token.Length && token[count] is >= '0' and <= '9')
            count++;
        token = token[count..];
        return count;
    }
}
