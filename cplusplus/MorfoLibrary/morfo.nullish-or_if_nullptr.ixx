export module morfo.nullish:or_if_nullptr;

import :common;
import std;

namespace morfo::detail
{
	// The last type of a pack. It is what tells the two optional shapes
	// apart: a run of optionals ending in another optional answers with an
	// optional, one ending in a plain value answers with the value. Only
	// the last argument decides, so the run's own length does not matter
	// and the arity can be free.
	template<typename... Ts>
	using last_t = std::remove_cvref_t<std::tuple_element_t<sizeof...(Ts) - 1, std::tuple<Ts...>>>;
}

export namespace morfo
{
	/*
	 * Returns the first non-null argument. Pure null-coalescing: zero, empty
	 * strings, and false are all valid values, so none of them triggers the
	 * fallback — that is what separates or_if_nullptr from or_if_falsy.
	 *
	 *   int* found = morfo::or_if_nullptr(primary, secondary, fallback);
	 *   std::optional<int> first = morfo::or_if_nullptr(opt1, opt2);
	 *   int settled = morfo::or_if_nullptr(opt1, opt2, 0);
	 *
	 * Two arguments or more, with no upper bound. Works with pointers
	 * (nullptr check) and std::optional (has_value check). Every argument
	 * must have the same type: mixing an optional<std::string> with a
	 * string literal gives no viable overload, because T cannot deduce to
	 * both.
	 */

	// For pointers. The pack is constrained rather than fixed at T so that a
	// bare nullptr can be passed among them.
	template<typename T, std::convertible_to<T>... Rest>
		requires std::is_pointer_v<T> && (sizeof...(Rest) >= 1)
	[[nodiscard]] constexpr T or_if_nullptr(T v, Rest... rest)
	{
		const T values[]{v, static_cast<T>(rest)...};
		for (const T p : values)
			if (p != nullptr) return p;
		// Every one was null, so the last one is too — and the last one is
		// the caller's own fallback, which is the meaningful answer.
		return values[sizeof...(Rest)];
	}

	// For std::optional, two arguments: the base case of the run below, and
	// where the answer's type is settled. An optional fallback keeps the
	// answer in an optional; a plain one unwraps it. Both arms are needed:
	// without the optional-to-optional one, or_if_nullptr(opt1, opt2)
	// would match the non-nullable catch-all at the bottom, whose body is
	// `return v;`, and answer the first optional even when that one is
	// empty and the second holds a value.
	template<typename T, typename U>
		requires (detail::is_optional_v<std::remove_cvref_t<U>> || std::convertible_to<U, T>)
	[[nodiscard]] constexpr auto or_if_nullptr(const std::optional<T>& v, const U& fallback)
	{
		if constexpr (detail::is_optional_v<std::remove_cvref_t<U>>)
			return v.has_value() ? v : fallback;
		else
			return v.has_value() ? v.value() : static_cast<T>(fallback);
	}

	// For std::optional, three arguments or more: peel one and recurse, so
	// the type the two-argument case settles on is the type of the whole
	// run. The tail is not evaluated when v is engaged, and the arguments
	// were evaluated by the caller either way.
	template<typename T, typename... Rest>
		requires (sizeof...(Rest) >= 1)
	[[nodiscard]] constexpr auto or_if_nullptr(const std::optional<T>& v, const std::optional<T>& v2, const Rest&... rest)
	{
		if (v.has_value())
		{
			if constexpr (detail::is_optional_v<detail::last_t<Rest...>>)
				return v;
			else
				return v.value();
		}
		return or_if_nullptr(v2, rest...);
	}

	// For regular types: nothing here is nullable, so the first argument is
	// already the answer. Constrained away from pointers and optionals so it
	// cannot out-compete the overloads above.
	template<typename T, typename... Rest>
		requires (!std::is_pointer_v<T> && !detail::is_optional_v<T> && sizeof...(Rest) >= 1)
	[[nodiscard]] constexpr T or_if_nullptr(const T& v, const Rest&...)
	{
		return v;
	}
}
