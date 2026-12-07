export module morfo.combinatorics:permutations;

import :common;
import std;

export namespace morfo
{
	// Every ordered selection of `r` elements of `range`, lazily, as a
	// fresh std::vector each. `r` defaults to the whole input — every
	// full ordering.
	//
	//   for (const auto& ordering : morfo::permutations(arr))
	//       morfo::println(ordering);
	//
	// Why this qualifies with std::ranges::next_permutation shipped.
	// They answer different questions, which is why this port keeps the
	// library's pair and adds this one. next_permutation steps one
	// arrangement at a time inside a loop the caller already wrote, over
	// the *whole* sequence, ordered by the element type's own `<` — so it
	// needs the input sorted first to reach every arrangement, it cannot
	// take an r, and it walks distinct arrangements, folding a repeated
	// element's two orderings into one. This enumerates from the outside
	// by position, takes an r, and hands back a range that composes.
	//
	// Selections are by **position, not by value**, in lexicographic
	// order of those positions, exactly as itertools.permutations does:
	// the input is never sorted and duplicates are never eliminated.
	//
	// r == 0 yields exactly one empty selection; r greater than the input
	// yields nothing at all, which is an empty sequence rather than a
	// failure. A negative r is the failure: std::invalid_argument.
	//
	// Lazy, and each item is a new vector rather than one reused buffer,
	// so collecting the range gives n!/(n-r)! distinct orderings and not
	// that many copies of the last one. The range is single-pass: it is
	// one cursor, and begin() rewinds it.
	template<std::ranges::viewable_range R>
		requires std::ranges::random_access_range<R> && std::ranges::sized_range<R>
	[[nodiscard]] auto permutations(R&& range, std::ptrdiff_t r)
	{
		using view = detail::selection_view<detail::permutation_stepper, std::views::all_t<R>>;
		return view{ std::views::all(std::forward<R>(range)), detail::checked_r(r, "permutations") };
	}

	template<std::ranges::viewable_range R>
		requires std::ranges::random_access_range<R> && std::ranges::sized_range<R>
	[[nodiscard]] auto permutations(R&& range)
	{
		const auto n = std::ranges::ssize(range);
		return permutations(std::forward<R>(range), n);
	}
}
