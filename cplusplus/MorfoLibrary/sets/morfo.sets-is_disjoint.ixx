export module morfo.sets:is_disjoint;

import :common;
import std;

export namespace morfo
{
	// Whether the two sets share no element at all.
	//
	//   std::unordered_set<int> evens{2, 4}, odds{1, 3};
	//   bool apart = morfo::is_disjoint(evens, odds);   // true
	//
	// This one has no standard-library spelling in any form: the fold is
	// std::ranges::none_of with a capturing lambda that names the second
	// set again inside itself. std::ranges::set_intersection builds the
	// intersection to find out whether it is empty, which is the
	// allocation the question does not need.
	//
	// Allocates nothing and stops at the first shared element. Two empty
	// sets are disjoint; a set is disjoint from itself only when empty.
	//
	// Walks the smaller side where both sides can be asked and both know
	// their size, which is the O(min(|s|, |other|)) bound — the lookups
	// are the cost, and there are fewer of them from the smaller set.
	template<std::ranges::input_range S, class Other>
		requires detail::queryable_with<Other, const S&>
	[[nodiscard]] constexpr bool is_disjoint(const S& s, const Other& other)
	{
		if constexpr (detail::queryable_with<S, const Other&> && detail::both_sized<S, Other>) {
			if (std::ranges::size(other) < std::ranges::size(s)) {
				for (auto&& x : other)
					if (s.contains(x))
						return false;

				return true;
			}
		}

		for (auto&& x : s)
			if (other.contains(x))
				return false;

		return true;
	}
}
