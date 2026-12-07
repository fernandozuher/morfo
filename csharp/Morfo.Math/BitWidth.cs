using System.Numerics;

namespace Morfo.Math;

/// <summary>
/// The number of bits needed to write an integer: the position of its
/// highest one bit plus one, and 0 for 0. The BCL spells it as a subtraction,
/// <c>32 - BitOperations.LeadingZeroCount(n)</c>, which writes the type's
/// width into the call site and goes wrong the day the variable becomes a
/// <c>long</c> and the <c>32</c> stays.
/// </summary>
/// <remarks>
/// <para>
/// Extension methods, one per type, so the width comes from the receiver:
/// <c>n.BitWidth()</c>. Generic math's <c>GetShortestBitLength()</c> agrees
/// on a non-negative number but is no route to it: it is an explicit
/// implementation of <c>IBinaryInteger&lt;T&gt;</c>, so a plain <c>int</c>
/// reaches it only through a generic method or a boxing cast, it returns a
/// <c>long</c>, and on a negative number it measures the shortest
/// two's-complement spelling — 1 for <c>-1</c> — where this gives the type's
/// width.
/// </para>
/// <para>
/// <c>popcount</c> and <c>trailing_zeros</c> are not here:
/// <c>BitOperations.PopCount</c> and <c>BitOperations.TrailingZeroCount</c>
/// answer them in one call. See docs/modules/math.md.
/// </para>
/// </remarks>
public static class BitWidthExtensions
{
    /// <summary>
    /// Returns the number of bits needed to write <paramref name="n"/>, in
    /// <c>[0, 32]</c>: <c>10.BitWidth()</c> is 4, since 10 is <c>1010</c>. A
    /// negative <paramref name="n"/> has its sign bit set, so its width is the
    /// type's, 32 — the two's-complement width, not the magnitude's. O(1), one
    /// leading-zero count.
    /// </summary>
    /// <example><code>int bits = n.BitWidth();</code></example>
    /// <param name="n">The number to measure.</param>
    /// <returns>The bits needed to write <paramref name="n"/>.</returns>
    public static int BitWidth(this int n) => 32 - BitOperations.LeadingZeroCount((uint)n);

    /// <summary>
    /// Returns the number of bits needed to write <paramref name="n"/>, in
    /// <c>[0, 32]</c>; 0 for 0. O(1).
    /// </summary>
    /// <example><code>int bits = mask.BitWidth();</code></example>
    /// <param name="n">The number to measure.</param>
    /// <returns>The bits needed to write <paramref name="n"/>.</returns>
    public static int BitWidth(this uint n) => 32 - BitOperations.LeadingZeroCount(n);

    /// <summary>
    /// Returns the number of bits needed to write <paramref name="n"/>, in
    /// <c>[0, 64]</c>; 0 for 0, and 64 for a negative <paramref name="n"/>,
    /// as the <c>int</c> overload gives 32. O(1).
    /// </summary>
    /// <example><code>int bits = total.BitWidth();</code></example>
    /// <param name="n">The number to measure.</param>
    /// <returns>The bits needed to write <paramref name="n"/>.</returns>
    public static int BitWidth(this long n) => 64 - BitOperations.LeadingZeroCount((ulong)n);

    /// <summary>
    /// Returns the number of bits needed to write <paramref name="n"/>, in
    /// <c>[0, 64]</c>; 0 for 0. O(1).
    /// </summary>
    /// <example><code>int bits = hash.BitWidth();</code></example>
    /// <param name="n">The number to measure.</param>
    /// <returns>The bits needed to write <paramref name="n"/>.</returns>
    public static int BitWidth(this ulong n) => 64 - BitOperations.LeadingZeroCount(n);
}
