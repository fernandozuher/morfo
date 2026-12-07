export module morfo.nullish:common;

import std;

// Shared by the :or_if_nullptr and :or_if_falsy partitions, which both have to
// tell an optional from every other type — or_if_nullptr to unwrap it,
// or_if_falsy to answer
// ranges::empty for it. Defining it in each partition instead left two
// definitions of one entity in a single module, one exported and one not.
namespace morfo::detail
{
	template<typename T>
	inline constexpr bool is_optional_v = false;

	template<typename U>
	inline constexpr bool is_optional_v<std::optional<U>> = true;
}
