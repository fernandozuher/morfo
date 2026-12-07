using System.Globalization;

namespace Morfo.Tests;

/// Cultures that write numbers unlike the invariant one. The separators are set by hand, so a test
/// does not depend on which ICU data the machine has, or whether it has any.
public static class Cultures
{
    public static CultureInfo Named(string name) => name switch
    {
        "invariant" => CultureInfo.InvariantCulture,
        "pt-BR" => Build(name, ",", ".", "-"),
        "sv-SE" => Build(name, ",", " ", "−"),
        _ => throw new ArgumentException("no such test culture: " + name),
    };

    private static CultureInfo Build(string name, string decimalSeparator, string groupSeparator, string negativeSign)
    {
        CultureInfo culture;
        try
        {
            culture = (CultureInfo)new CultureInfo(name).Clone();
        }
        catch (CultureNotFoundException)
        {
            culture = (CultureInfo)CultureInfo.InvariantCulture.Clone();
        }

        NumberFormatInfo numbers = culture.NumberFormat;
        numbers.NumberDecimalSeparator = decimalSeparator;
        numbers.NumberGroupSeparator = groupSeparator;
        numbers.NegativeSign = negativeSign;
        return culture;
    }
}
