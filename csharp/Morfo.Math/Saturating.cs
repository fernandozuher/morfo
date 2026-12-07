namespace Morfo.Math;

/// <summary>
/// Addition and subtraction that <strong>clamp</strong> at the type's bounds
/// instead of wrapping: <c>SaturatingAdd(int.MaxValue, 1)</c> is
/// <c>int.MaxValue</c>. The BCL has saturating <em>conversions</em>
/// (<c>int.CreateSaturating</c>) and saturating vector arithmetic, but no
/// saturating scalar add or subtract.
/// </summary>
/// <remarks>
/// <para>
/// The <c>int</c> pair has a fold — <c>System.Math.Clamp((long) a + b,
/// int.MinValue, int.MaxValue)</c> — and the <c>long</c> pair is why this is
/// here: there is no wider type to widen into, and that is the case where
/// saturating arithmetic matters most. So the <c>int</c> overloads widen and
/// the <c>long</c> overloads compare against the bound before the operation,
/// never after it.
/// </para>
/// <para>
/// Static, not an extension: C# has no free functions, and the BCL's own
/// scalar arithmetic is static too (<c>System.Math.Clamp</c>), so there is no
/// chainable shape to take. <c>using static Morfo.Math.Saturating;</c> spells
/// the calls <c>SaturatingAdd(a, b)</c> and <c>SaturatingSub(a, b)</c>, as
/// the other ports do. See docs/modules/math.md.
/// </para>
/// </remarks>
public static class Saturating
{
    /// <summary>
    /// Returns <c>a + b</c>, clamped to <c>int.MinValue</c> or
    /// <c>int.MaxValue</c> instead of wrapping. Widens to <c>long</c>, where
    /// the sum of two <c>int</c>s cannot overflow, and clamps that.
    /// </summary>
    /// <example><code>int capped = Saturating.SaturatingAdd(int.MaxValue, 1); // int.MaxValue</code></example>
    public static int SaturatingAdd(int a, int b)
    {
        long sum = (long)a + b;
        return sum > int.MaxValue ? int.MaxValue
            : sum < int.MinValue ? int.MinValue
            : (int)sum;
    }

    /// <summary>
    /// Returns <c>a + b</c>, clamped to <c>long.MinValue</c> or
    /// <c>long.MaxValue</c> instead of wrapping. There is no wider type to
    /// widen into, so the bound is compared against <strong>before</strong>
    /// the addition — <c>a + b</c> would already have wrapped by the time it
    /// could be tested.
    /// </summary>
    /// <example><code>long capped = Saturating.SaturatingAdd(long.MaxValue, 1); // long.MaxValue</code></example>
    public static long SaturatingAdd(long a, long b)
    {
        if (b > 0 && a > long.MaxValue - b)
            return long.MaxValue;
        if (b < 0 && a < long.MinValue - b)
            return long.MinValue;
        return a + b;
    }

    /// <summary>
    /// Returns <c>a - b</c>, clamped to <c>int.MinValue</c> or
    /// <c>int.MaxValue</c> instead of wrapping. Widens to <c>long</c> and
    /// clamps that.
    /// </summary>
    /// <example><code>int floored = Saturating.SaturatingSub(int.MinValue, 1); // int.MinValue</code></example>
    public static int SaturatingSub(int a, int b)
    {
        long difference = (long)a - b;
        return difference > int.MaxValue ? int.MaxValue
            : difference < int.MinValue ? int.MinValue
            : (int)difference;
    }

    /// <summary>
    /// Returns <c>a - b</c>, clamped to <c>long.MinValue</c> or
    /// <c>long.MaxValue</c> instead of wrapping. Compares against the bound
    /// before subtracting, as the <c>long</c> addition does — and note
    /// <c>SaturatingSub(0, long.MinValue)</c> is <c>long.MaxValue</c>, since
    /// the true answer has no representation.
    /// </summary>
    /// <example><code>long floored = Saturating.SaturatingSub(long.MinValue, 1); // long.MinValue</code></example>
    public static long SaturatingSub(long a, long b)
    {
        if (b < 0 && a > long.MaxValue + b)
            return long.MaxValue;
        if (b > 0 && a < long.MinValue + b)
            return long.MinValue;
        return a - b;
    }
}
