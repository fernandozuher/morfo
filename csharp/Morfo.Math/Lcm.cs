namespace Morfo.Math;

/// <summary>
/// Folds the least common multiple over a sequence of integers — the
/// counterpart to <c>Gcd</c>, which the BCL also lacks for primitives.
/// </summary>
public static class LcmExtensions
{
    /// <summary>
    /// Returns the lcm of <paramref name="values"/>. Empty input gives 1,
    /// the fold's identity (lcm(1, x) = x); any 0 makes the result 0.
    /// Each step divides by the gcd before multiplying (a / g * b),
    /// keeping the intermediate as small as the math allows — but a true
    /// lcm outside the type wraps, C#'s default unchecked arithmetic.
    /// Enumerates <paramref name="values"/> once. See docs/modules/math.md.
    /// </summary>
    /// <example><code>int lcmOfA = a.Lcm();</code></example>
    public static int Lcm(this IEnumerable<int> values)
    {
        int acc = 1;
        foreach (int v in values)
        {
            if (v == 0)
                return 0;
            int m = unchecked(acc / GcdExtensions.Gcd2(acc, v) * v);
            acc = m < 0 ? unchecked(-m) : m;
        }
        return acc;
    }

    /// <summary>
    /// Returns the lcm of <paramref name="values"/>. Same contract as the
    /// <c>int</c> overload.
    /// </summary>
    public static long Lcm(this IEnumerable<long> values)
    {
        long acc = 1;
        foreach (long v in values)
        {
            if (v == 0)
                return 0;
            long m = unchecked(acc / GcdExtensions.Gcd2(acc, v) * v);
            acc = m < 0 ? unchecked(-m) : m;
        }
        return acc;
    }
}
