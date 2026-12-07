export module morfo.combinatorics:combinations;

import :common;
import std;

export namespace morfo
{
	// Every unordered selection of `r` elements of `range`, lazily, as a
	// fresh std::vector each.
	//
	//   for (const auto& pair : morfo::combinations(arr, 2))
	//       morfo::println(pair);
	//
	// The standard library has next_permutation and prev_permutation and
	// nothing at all for this: the fold is a boolean selection mask sorted
	// the wrong way round and walked with next_permutation, or r nested
	// loops written out by hand for the one r the caller needed. Both are
	// puzzles; neither composes.
	//
	// Selections are by **position, not by value**, in lexicographic order
	// of those positions, so a repeated element yields repeated
	// selections and the input's own order is what comes out — the input
	// is never sorted, and duplicates are never eliminated. This is what
	// itertools.combinations does.
	//
	// r == 0 yields exactly one empty selection; r greater than the input
	// yields nothing at all, which is an empty sequence rather than a
	// failure. A negative r is the failure: std::invalid_argument.
	//
	// Lazy, and each item is a new vector rather than one reused buffer,
	// so `morfo::combinations(arr, 2) | std::ranges::to<std::vector>()` is
	// C(n, 2) distinct selections and not C(n, 2) copies of the last one.
	// The range is single-pass: it is one cursor, and begin() rewinds it.
	template<std::ranges::viewable_range R>
		requires std::ranges::random_access_range<R> && std::ranges::sized_range<R>
	[[nodiscard]] auto combinations(R&& range, std::ptrdiff_t r)
	{
		using view = detail::selection_view<detail::combination_stepper, std::views::all_t<R>>;
		return view{ std::views::all(std::forward<R>(range)), detail::checked_r(r, "combinations") };
	}
}
