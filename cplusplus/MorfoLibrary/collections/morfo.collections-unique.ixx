export module morfo.collections:unique;

import std;

export namespace morfo
{
	// Removes adjacent duplicates in place — the erase(ranges::unique)
	// idiom under one name — and returns the container for chaining.
	// Adjacent, not global, exactly like std::unique: on sorted input
	// that is full deduplication; ranges::sort first otherwise.
	//
	//   vector<int> ranked = morfo::readln();
	//   morfo::unique(ranked);
	template<class C>
		requires requires(C& c) {
			std::ranges::unique(c);
			c.erase(std::ranges::begin(c), std::ranges::end(c));
		}
	constexpr C& unique(C& c)
	{
		auto removed = std::ranges::unique(c);
		c.erase(removed.begin(), removed.end());
		return c;
	}
}
