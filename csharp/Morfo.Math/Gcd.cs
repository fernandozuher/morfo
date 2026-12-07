namespace Morfo.Math;

/// <summary>
/// Folds the greatest common divisor over a sequence of integers —
/// primitives the BCL has no gcd for
/// (<c>BigInteger.GreatestCommonDivisor</c> being the only spelling it
/// ships). An extension method, like <c>AggregateMany</c>: an operation
/// over a sequence takes the host's chainable form.
/// </summary>
public static class GcdExtensions
{
    /// <summary>
    /// Returns the gcd of <paramref name="values"/>. Empty input gives 0,
    /// the fold's identity (gcd(0, x) = x). The result is never negative
    /// — gcd of {-4, 6} is 2 — except for the one value with no
    /// non-negative absolute, <c>MinValue</c>, which wraps to itself.
    /// Stops as soon as the running gcd reaches 1, since nothing divides
    /// 1 but itself and no later element can change the answer — so
    /// <paramref name="values"/> is enumerated once but not necessarily
    /// to the end. See docs/modules/math.md.
    /// </summary>
    /// <example><code>int gcdOfB = b.Gcd();</code></example>
    public static int Gcd(this IEnumerable<int> values)
    {
        int acc = 0;
        foreach (int v in values)
        {
            acc = Gcd2(acc, v);
            if (acc == 1)
                return 1;
        }
        return acc;
    }

    /// <summary>
    /// Returns the gcd of <paramref name="values"/>. Same contract as the
    /// <c>int</c> overload.
    /// </summary>
    public static long Gcd(this IEnumerable<long> values)
    {
        long acc = 0;
        foreach (long v in values)
        {
            acc = Gcd2(acc, v);
            if (acc == 1)
                return 1;
        }
        return acc;
    }

    // Two guards, neither of which `unchecked` can supply. `MinValue % -1`
    // throws OverflowException whatever the arithmetic context, because
    // the divide instruction itself overflows — so the mathematical
    // remainder, 0, is supplied directly. And the negation is not
    // System.Math.Abs, which throws on MinValue for the same reason;
    // unchecked negation wraps instead, the contract documented above.
    internal static int Gcd2(int a, int b)
    {
        while (b != 0)
            (a, b) = (b, b == -1 ? 0 : a % b);
        return a < 0 ? unchecked(-a) : a;
    }

    internal static long Gcd2(long a, long b)
    {
        while (b != 0)
            (a, b) = (b, b == -1 ? 0 : a % b);
        return a < 0 ? unchecked(-a) : a;
    }
}
