export module morfo.collections:reduce_many;

import std;

export namespace morfo
{
	// Runs every fold over `range` in one pass, returning their results as a
	// tuple, positionally. Folds are given as alternating operation and seed
	// arguments, and each keeps its own accumulator type:
	//
	//   auto [sum, biggest, joined] = morfo::reduce_many(
	//       morfo::read<int>(5),
	//       std::plus{}, 0,
	//       std::ranges::max, 0,
	//       [](std::string a, int v) { return a + std::to_string(v); }, std::string{});
	//
	// Use std::ranges::min/max, not std::min/max: only the ranges ones are
	// objects. The others are overloaded function templates and cannot be
	// passed by name — not even as std::min<int>.
	//
	// Traverses `range` once, so an input_range that is not a forward_range
	// works. Empty input returns the seeds.
	// See docs/modules/collections.md.
	template<std::ranges::input_range R, class... Args>
	[[nodiscard]] constexpr auto reduce_many(R&& range, Args... args)
	{
		static_assert(sizeof...(Args) % 2 == 0,
			"reduce_many takes alternating operation and seed arguments; "
			"an odd count means one of them is missing");

		auto folds = std::tie(args...);
		constexpr std::size_t count = sizeof...(Args) / 2;

		auto accumulators = [&]<std::size_t... I>(std::index_sequence<I...>)
		{
			// Spelled out, not std::tuple{...}: deduction would take a seed
			// that is itself a pair or tuple and unpack it, or copy it.
			return std::tuple<std::tuple_element_t<2 * I + 1, std::tuple<Args...>>...>{
				std::get<2 * I + 1>(folds)...};
		}(std::make_index_sequence<count>{});

		for (auto&& value : range)
			[&]<std::size_t... I>(std::index_sequence<I...>)
			{
				((std::get<I>(accumulators) = std::get<2 * I>(folds)(
					  std::move(std::get<I>(accumulators)), value)),
					...);
			}(std::make_index_sequence<count>{});

		return accumulators;
	}
}
