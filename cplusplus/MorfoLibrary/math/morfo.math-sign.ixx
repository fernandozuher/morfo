export module morfo.math:sign;

import std;

export namespace morfo
{
	// -1, 0 or 1, by the sign of an integer.
	//
	//   int direction = morfo::sign(target - current);
	//
	// The standard library has nothing that reports a sign: std::copysign
	// transfers one onto another value, and <=> gives an ordering
	// category rather than a number. The corpus fold is this same
	// expression written out at the call site with a comment explaining
	// it, which is the ceremony the name replaces.
	//
	// Branchless, and deliberately so: (n > 0) - (n < 0) is two
	// comparisons and a subtraction, no jump. For an unsigned argument the
	// second comparison folds away at compile time and the answer is 0 or
	// 1, which is what a sign means there.
	//
	// The result is `int`, not the argument's type — a sign is one of
	// three values, not a number in the argument's range. Integers only:
	// a float sign would owe an answer for -0.0 and for NaN, and
	// std::copysign is already the float case. `bool` is excluded, having
	// no negative to report.
	template<class T>
		requires std::integral<T> && (!std::same_as<T, bool>)
	[[nodiscard]] constexpr int sign(T n) noexcept
	{
		return (n > T{ 0 }) - (n < T{ 0 });
	}
}
