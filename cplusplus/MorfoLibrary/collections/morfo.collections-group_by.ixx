export module morfo.collections:group_by;

import std;

export namespace morfo
{
	// The elements of a range gathered by a key: a map from each key to
	// the elements that produced it, each list in the input's own order.
	// The sibling of counter — counter keeps how many, group_by keeps
	// which.
	//
	//   auto by_parity = morfo::group_by(arr, [](int x) { return x % 2; });
	//   auto sorted_keys = morfo::group_by<std::map<int, std::vector<int>>>(arr, keyfn);
	//
	// The standard library has no grouping into a map: std::views::chunk_by
	// groups consecutive runs only, so on unsorted input one key comes
	// back as several groups. The idiom is a map and a loop written by
	// hand.
	//
	// key is called exactly once per element, through std::invoke, so a
	// pointer to member works too. The groups come in whatever order the
	// map gives: unordered by default, sorted when Map is a std::map.
	// Empty input gives an empty map. O(n) expected, one hash per element.
	template<class Map, std::ranges::input_range R, class F>
	[[nodiscard]] Map group_by(R&& range, F&& key)
	{
		Map groups;
		for (auto&& x : range)
			groups[std::invoke(key, x)].push_back(x);
		return groups;
	}

	template<std::ranges::input_range R, class F,
		class Map = std::unordered_map<
			std::remove_cvref_t<std::invoke_result_t<F&, std::ranges::range_reference_t<R>>>,
			std::vector<std::ranges::range_value_t<R>>>>
		Map group_by(R&& range, F&& key)
	{
		return group_by<Map>(std::forward<R>(range), std::forward<F>(key));
	}
}
