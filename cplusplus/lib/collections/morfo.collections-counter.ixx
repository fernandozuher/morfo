export module morfo.collections:counter;

import std;

export namespace morfo
{
	// How many times each value of `range` occurs, as a map from the value
	// to its count. The map is std::unordered_map<value, std::size_t> unless
	// one is named: counter<std::map<int, int>>(v) keeps the keys in order.
	template<class Map, std::ranges::input_range R>
		requires requires(Map counts, std::ranges::range_reference_t<R> x) { ++counts[x]; }
	[[nodiscard]] Map counter(R&& range)
	{
		Map counts;
		for (auto&& x : range)
			++counts[x];
		return counts;
	}

	template<std::ranges::input_range R,
		class Map = std::unordered_map<std::ranges::range_value_t<R>, std::size_t>>
		Map counter(R&& range)
	{
		return counter<Map>(std::forward<R>(range));
	}
}
