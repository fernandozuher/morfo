export module morfo.math:gcd;

import :common;
import std;

export namespace morfo
{
	// Folds the greatest common divisor over an already-materialized range
	// of integers — the fold std::gcd's two-scalar shape leaves to
	// ceremony, the same ground on which sum wraps fold_left.
	//
	//   int gcd_of_b = morfo::gcd(b);
	//
	// Empty input returns 0, the fold's identity (gcd(0, x) = x). The
	// result is never negative — gcd of {-4, 6} is 2 — except for the one
	// value with no non-negative absolute, the type's minimum, which keeps
	// its own value. Result is the element type.
	//
	// Returns at the first prefix whose gcd is 1: nothing divides 1 but
	// itself, so no later element can change the answer. That is why this
	// is a loop and not std::ranges::fold_left, which has no way to stop
	// early — and it means an input_range is consumed only as far as the
	// answer needs, exactly as lcm's zero short-circuit already leaves it.
	template<std::ranges::input_range R>
		requires detail::gcd_integer<std::ranges::range_value_t<R>>
	[[nodiscard]] constexpr std::ranges::range_value_t<R> gcd(R&& range)
	{
		using T = std::ranges::range_value_t<R>;

		T acc{};
		for (auto&& value : range) {
			acc = detail::gcd2<T>(acc, static_cast<T>(value));
			if (acc == T{1})
				return T{1};
		}

		return acc;
	}
}
