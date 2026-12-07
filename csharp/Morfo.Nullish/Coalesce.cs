namespace Morfo.Nullish;

using System.Collections;
using System.Numerics;
using System.Runtime.CompilerServices;

/// <summary>
/// Coalescing utilities: OrIfNull returns the first non-null argument,
/// OrIfFalsy the first that is not falsy by morfo's definition.
/// </summary>
public static class Coalesce
{
    /// <summary>
    /// Returns the first non-null argument.
    ///
    /// Pure null-coalescing: zero, empty strings, and false are all valid values.
    /// A zero or empty string won't trigger the fallback.
    /// </summary>
    /// <typeparam name="T">the type of the values</typeparam>
    /// <param name="values">the values to check</param>
    /// <returns>the first non-null value, or null if every argument is null (including when there are none)</returns>
    /// <example>
    /// Coalesce.OrIfNull&lt;int?&gt;(null, 0, 10)       // returns 0
    /// Coalesce.OrIfNull&lt;string?&gt;(null, "", "hi")  // returns ""
    /// Coalesce.OrIfNull&lt;int?&gt;(null, null, 42)     // returns 42
    /// </example>
    public static T? OrIfNull<T>(params ReadOnlySpan<T?> values)
    {
        foreach (var v in values)
        {
            if (v != null)
            {
                return v;
            }
        }
        // Every argument was null, so the last one is too — returning it
        // would throw on no arguments and say nothing extra otherwise.
        return default;
    }

    // An int, a long, a double, a bool or a char is asked as what it is:
    // boxing it to ask is an allocation an argument. Every other type is asked
    // through object, where its own type is found.
    private static bool IsFalsy<T>(T v)
    {
        if (typeof(T) == typeof(int)) return Unsafe.As<T, int>(ref v) == 0;
        if (typeof(T) == typeof(long)) return Unsafe.As<T, long>(ref v) == 0;
        if (typeof(T) == typeof(double)) return Unsafe.As<T, double>(ref v) == 0;
        if (typeof(T) == typeof(bool)) return !Unsafe.As<T, bool>(ref v);
        if (typeof(T) == typeof(char)) return Unsafe.As<T, char>(ref v) == '\0';
        return IsFalsyObject(v);
    }

    private static bool IsFalsyObject(object? v)
    {
        if (v == null) return true;
        if (v is bool b) return !b;
        // A char is an integer type of the language, and NUL is its zero.
        if (v is char ch) return ch == '\0';
        if (v is byte by) return by == 0;
        if (v is sbyte sb) return sb == 0;
        if (v is short s) return s == 0;
        if (v is ushort us) return us == 0;
        if (v is int i) return i == 0;
        if (v is uint ui) return ui == 0;
        if (v is long l) return l == 0;
        if (v is ulong ul) return ul == 0;
        if (v is float f) return f == 0;
        if (v is double d) return d == 0;
        if (v is decimal dec) return dec == 0;
        if (v is nint ni) return ni == 0;
        if (v is nuint nu) return nu == 0;
        if (v is Int128 i128) return i128 == 0;
        if (v is UInt128 u128) return u128 == 0;
        if (v is BigInteger big) return big.IsZero;
        if (v is Half half) return half == Half.Zero;
        if (v is Complex complex) return complex == Complex.Zero;
        if (v is string str) return str == "";
        if (v is ICollection col) return col.Count == 0;
        // HashSet<T> and Dictionary<K, V> implement only the generic
        // ICollection<T>, not the non-generic one tested above, so without
        // this an empty HashSet is truthy in C# and falsy in every other
        // port. Enumerating is the only way to ask an arbitrary sequence
        // whether it is empty; it advances a lazy one by a single element.
        if (v is IEnumerable seq)
        {
            IEnumerator e = seq.GetEnumerator();
            try
            {
                return !e.MoveNext();
            }
            finally
            {
                (e as IDisposable)?.Dispose();
            }
        }
        return false;
    }

    /// <summary>
    /// Returns the first truthy argument, where falsy is: false, 0, empty string,
    /// empty collections, and null.
    /// </summary>
    /// <typeparam name="T">the type of the values</typeparam>
    /// <param name="values">the values to check</param>
    /// <returns>
    /// the first truthy value; the last argument if every one is falsy;
    /// or default(T) if there are no arguments at all
    /// </returns>
    /// <example>
    /// Coalesce.OrIfFalsy(0, 10)              // returns 10
    /// Coalesce.OrIfFalsy("", "default")      // returns "default"
    /// Coalesce.OrIfFalsy(false, true)        // returns true
    /// </example>
    public static T OrIfFalsy<T>(params ReadOnlySpan<T> values)
    {
        foreach (var v in values)
        {
            if (!IsFalsy(v))
            {
                return v;
            }
        }
        // The last argument, not default(T): two falsy values need not be
        // equal — distinct empty collections are all falsy — so the caller's
        // own last value is the meaningful answer. Guarded because with no
        // arguments there is no last one.
        return values.Length > 0 ? values[^1] : default!;
    }
}
