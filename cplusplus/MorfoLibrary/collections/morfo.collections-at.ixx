export module morfo.collections:at;

import std;

export namespace morfo
{
	/*
	 * Returns the element of `range` at `index`, where a negative index
	 * counts from the end: -1 is the last element, -ssize(range) the first.
	 *
	 *   const auto scores = morfo::readln<std::vector<int>>();
	 *   const int last = morfo::at(scores, -1);
	 *
	 * Throws std::out_of_range when the index does not land inside the
	 * range, which is what this has over scores[scores.size() - 1]: that
	 * expression is undefined behaviour on an empty container, size() being
	 * unsigned, and it names the range twice.
	 *
	 * The result is a reference, so it is assignable where the range is
	 * mutable, and no element is copied. It borrows from `range` for as
	 * long as `range` lives — binding it to a name outlives a temporary
	 * argument, exactly as back() or operator[] would.
	 */
	template<std::ranges::random_access_range R>
		requires std::ranges::sized_range<R>
	[[nodiscard]] constexpr std::ranges::range_reference_t<R> at(R&& range, std::ranges::range_difference_t<R> index)
	{
		const auto size = std::ranges::ssize(range);
		const auto resolved = index < 0 ? index + size : index;
		if (resolved < 0 || resolved >= size)
			throw std::out_of_range(
				std::format("morfo::at: index {} out of range for length {}", index, size));
		return std::ranges::begin(range)[resolved];
	}
}
