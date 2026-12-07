export module morfo.collections:zip_longest;

import std;

export namespace morfo
{
	// Two ranges paired element by element until the **longer** one ends,
	// the shorter side filled with `fill`: {1, 2, 3} and {4, 5} with 0
	// give {1, 4}, {2, 5}, {3, 0}.
	//
	//   std::vector<std::pair<int, int>> pairs = morfo::zip_longest(arr, other, 0);
	//
	// The standard library's std::views::zip stops at the shorter range,
	// and nothing pads: the idiom is an index up to the longer size and
	// a bounds test on each side, written by hand.
	//
	// One T for both sides and the fill — the first range's element
	// type; the second range's elements and the fill convert to it. Any
	// two input ranges are accepted and walked once each; neither is
	// modified. Two empty ranges give an empty vector. O(max(n, m)).
	template<std::ranges::input_range A, std::ranges::input_range B,
		class T = std::ranges::range_value_t<A>>
		requires std::convertible_to<std::ranges::range_reference_t<B>, T>
			&& std::copy_constructible<T>
	[[nodiscard]] constexpr std::vector<std::pair<T, T>> zip_longest(A&& a, B&& b, const std::type_identity_t<T>& fill)
	{
		std::vector<std::pair<T, T>> pairs;
		if constexpr (std::ranges::sized_range<A> && std::ranges::sized_range<B>)
			pairs.reserve(std::max<std::size_t>(std::ranges::size(a), std::ranges::size(b)));

		auto x = std::ranges::begin(a);
		const auto x_end = std::ranges::end(a);
		auto y = std::ranges::begin(b);
		const auto y_end = std::ranges::end(b);

		for (; x != x_end && y != y_end; ++x, ++y)
			pairs.emplace_back(T(*x), T(*y));
		for (; x != x_end; ++x)
			pairs.emplace_back(T(*x), fill);
		for (; y != y_end; ++y)
			pairs.emplace_back(fill, T(*y));

		return pairs;
	}
}
