export module morfo.sets:is_subset;

import :common;
import std;

export namespace morfo
{
	// Whether every element of `s` is also in `other` — the relation the
	// standard library spells only as std::ranges::includes.
	//
	//   std::unordered_set<int> small{1, 2}, big{1, 2, 3};
	//   bool contained = morfo::is_subset(small, big);   // true
	//
	// Why this qualifies with `includes` in the library. `includes` needs
	// *sorted* ranges, so it works on std::set and never on
	// unordered_set — and its arguments read the other way round:
	// includes(other, s) is "s is a subset of other", a mistake that
	// compiles and gives the wrong answer instead of a diagnostic. Here
	// the call reads left to right, s first.
	//
	// Allocates nothing and stops at the first element of `s` that `other`
	// does not hold. An empty `s` is a subset of anything, including
	// another empty set; equal sets are subsets of each other.
	//
	// The size test in front is the O(min(|s|, |other|)) bound: a set with
	// more elements than another cannot be contained in it. It assumes
	// what a set is — distinct elements — so a std::multiset holding
	// duplicates is counted by size rather than by cardinality there.
	template<std::ranges::input_range S, class Other>
		requires detail::queryable_with<Other, const S&>
	[[nodiscard]] constexpr bool is_subset(const S& s, const Other& other)
	{
		if constexpr (detail::both_sized<S, Other>) {
			if (std::ranges::size(s) > std::ranges::size(other))
				return false;
		}

		for (auto&& x : s)
			if (!other.contains(x))
				return false;

		return true;
	}
}
