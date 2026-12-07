export module morfo.collections:distinct;

import std;

export namespace morfo
{
	// Every duplicate removed, wherever it sits, keeping the first
	// occurrence of each value in the input's own order: {1, 2, 1, 1, 3}
	// gives {1, 2, 3}. The order-preserving counterpart of unique, which
	// only merges neighbours, as std::ranges::unique does.
	//
	//   std::vector<int> seen_once = morfo::distinct(arr);
	//
	// The standard library has only the adjacent kind; the idiom is a
	// std::unordered_set beside a second vector, written by hand. Sorting
	// first and then calling unique answers another question — the
	// result comes back sorted, not in the input's order.
	//
	// Returns a new std::vector; the input is never modified, and any
	// input_range is accepted. Sameness is the element's own == and
	// std::hash. Empty input gives an empty vector. O(n) expected, one
	// hash set.
	template<std::ranges::input_range R>
		requires requires(const std::ranges::range_value_t<R>& x) {
			std::hash<std::ranges::range_value_t<R>>{}(x);
			{ x == x } -> std::convertible_to<bool>;
		}
	[[nodiscard("returns a new vector, and leaves what it was given as it was")]] std::vector<std::ranges::range_value_t<R>> distinct(R&& range)
	{
		using T = std::ranges::range_value_t<R>;

		std::vector<T> kept;
		std::unordered_set<T> seen;
		if constexpr (std::ranges::sized_range<R>) {
			kept.reserve(std::ranges::size(range));
			seen.reserve(std::ranges::size(range));
		}

		for (auto&& x : range) {
			if (seen.insert(x).second)
				kept.push_back(x);
		}

		return kept;
	}
}
