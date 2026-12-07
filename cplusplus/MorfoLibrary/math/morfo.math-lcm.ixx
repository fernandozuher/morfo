export module morfo.math:lcm;

import :common;
import std;

export namespace morfo
{
	// Folds the least common multiple over an already-materialized range
	// of integers — the counterpart to morfo::gcd.
	//
	//   int lcm_of_a = morfo::lcm(a);
	//
	// Empty input returns 1, the fold's identity (lcm(1, x) = x); any 0 in
	// the range makes the result 0. The result is never negative and is
	// the element type. Each step divides by the gcd before multiplying
	// (a / g * b), keeping the intermediate as small as the math allows —
	// but a true lcm outside the element type wraps, defined rather than
	// undefined, matching the C, Go, Java, C# and Rust ports.
	//
	// Stops at the first 0: nothing after it can move the answer. That is
	// why this is a loop and not std::ranges::fold_left, and it leaves an
	// input_range part-consumed, as gcd's stop at 1 does.
	template<std::ranges::input_range R>
		requires detail::gcd_integer<std::ranges::range_value_t<R>>
	[[nodiscard]] constexpr std::ranges::range_value_t<R> lcm(R&& range)
	{
		using T = std::ranges::range_value_t<R>;

		T acc{1};
		for (auto&& value : range) {
			acc = detail::lcm2<T>(acc, static_cast<T>(value));
			if (acc == T{0})
				return T{0};
		}

		return acc;
	}
}
