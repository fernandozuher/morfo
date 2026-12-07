export module morfo.sets:common;

import std;

namespace morfo::detail
{
	// The only thing these three relations ask of the set they look into:
	// a membership test taking the other set's element. `contains` is the
	// spelling std::set, std::multiset, std::unordered_set, std::flat_set
	// and the map templates have all shared since C++20, so the concept
	// admits every set shape in the standard library without naming one of
	// them — and admits a hand-written set that spells the same test.
	//
	// Deliberately not std::ranges::includes' requirement: that one needs
	// both ranges *sorted*, which rules out unordered_set, the set most
	// code reaches for.
	template<class Q, class R>
	concept queryable_with = requires(const Q& q, const std::ranges::range_reference_t<R>& x) {
		{ q.contains(x) } -> std::convertible_to<bool>;
	};

	// Both sides know their cardinality, so the smaller one can be the one
	// that is walked. Spelled on `const T&` because that is how the
	// relations take their arguments.
	template<class S, class Other>
	concept both_sized = std::ranges::sized_range<const S&> && std::ranges::sized_range<const Other&>;
}
