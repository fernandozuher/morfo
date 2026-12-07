export module morfo.sets:is_superset;

import :common;
import std;

export namespace morfo
{
	// Whether `s` holds every element of `other` — is_subset read the
	// other way round.
	//
	//   std::unordered_set<int> big{1, 2, 3}, small{1, 2};
	//   bool holds_all = morfo::is_superset(big, small);   // true
	//
	// It is the mirror, not a synonym: is_superset(s, other) asks about
	// the same pair in the opposite direction, and the argument order is
	// the reading order in both. That is the whole reason both names
	// exist rather than one — std::ranges::includes offers one direction
	// under an argument order that reads backwards, and a caller who has
	// to swap the arguments in their head is the caller who gets it wrong.
	//
	// Allocates nothing and stops at the first element of `other` that `s`
	// does not hold. An empty `s` is a superset only of another empty set.
	//
	// Not written as is_subset(other, s) so that the constraint names the
	// side it walks: `other` is the range here, `s` the one asked.
	template<class S, std::ranges::input_range Other>
		requires detail::queryable_with<S, const Other&>
	[[nodiscard]] constexpr bool is_superset(const S& s, const Other& other)
	{
		if constexpr (detail::both_sized<S, Other>) {
			if (std::ranges::size(other) > std::ranges::size(s))
				return false;
		}

		for (auto&& x : other)
			if (!s.contains(x))
				return false;

		return true;
	}
}
