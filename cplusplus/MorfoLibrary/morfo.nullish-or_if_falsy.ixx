export module morfo.nullish:or_if_falsy;

import :common;
import std;

namespace morfo::detail
{
	template<typename T>
	constexpr bool is_falsy(const T& v)
	{
		if constexpr (std::is_same_v<T, bool>) {
			return !v;
		} else if constexpr (std::is_arithmetic_v<T>) {
			return v == 0;
		} else if constexpr (std::is_same_v<T, std::nullptr_t>) {
			return true;
		} else if constexpr (std::is_same_v<T, std::nullopt_t>) {
			return true;
		} else if constexpr (is_optional_v<T>) {
			// Ahead of the range check, and stays there. C++26 made
			// std::optional a range of 0 or 1 elements, so ranges::empty
			// now reaches the same answer — but by way of a property the
			// type only acquired in this standard, where "an optional is
			// falsy when it holds nothing" is the rule being stated.
			return !v.has_value();
		} else if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>) {
			return v.empty();
		} else if constexpr (std::is_array_v<T> && std::is_same_v<std::remove_extent_t<T>, char>) {
			// A string literal deduces T to char[N] and is a range of
			// size N, counting the terminator — so "" is a range of
			// size 1 and the range arm below would call it truthy.
			// Compare as a string instead.
			return std::string_view{v}.empty();
		} else if constexpr (std::ranges::range<T>) {
			return std::ranges::empty(v);
		} else if constexpr (std::is_pointer_v<T>) {
			// Covers const char* too: a null pointer is falsy, and an
			// empty string behind a live pointer is falsy as well, so
			// that or_if_falsy("", x) and or_if_falsy(std::string{}, x) agree.
			if constexpr (std::is_same_v<std::remove_cv_t<std::remove_pointer_t<T>>, char>) {
				return v == nullptr || *v == '\0';
			} else {
				return v == nullptr;
			}
		} else {
			return false;
		}
	}

	// The result type, and the type every argument after the first is
	// converted to. Decayed, so that a string literal argument yields
	// a pointer rather than char[N] — the array type cannot be
	// returned, and no two literals of different length share one.
	//
	// decay_t<const T>, not decay_t<T>: `const T&` binding to a literal
	// deduces T as char[N] with the const already consumed, so plain
	// decay would give char* and refuse to hold a const char*. Adding
	// the const back before decaying yields const char*, while for
	// every non-array type decay still strips it as usual.
	template<typename T>
	using result_t = std::decay_t<const T>;

	// The tail, walked one argument at a time. Each is tested in its own
	// type — a string literal by the char[N] arm above, not as a decayed
	// pointer — and only the winner is converted to the result type, so
	// nothing here copies an argument it is going to discard.
	template<typename R, typename U>
	constexpr R or_rest(const U& last)
	{
		// The last argument is the answer whether or not it is falsy: two
		// falsy values need not be equal, so the caller's own last value
		// is the meaningful one.
		return static_cast<R>(last);
	}

	template<typename R, typename U, typename... Rest>
		requires (sizeof...(Rest) >= 1)
	constexpr R or_rest(const U& v, const Rest&... rest)
	{
		if (!is_falsy(v)) return static_cast<R>(v);
		return or_rest<R>(rest...);
	}
}

export namespace morfo
{
	/*
	 * Returns the first truthy argument, where falsy is: false, 0, empty
	 * string, empty collections, and null.
	 *
	 *   auto name = morfo::or_if_falsy(firstName, lastName, "Anonymous");
	 *   auto count = morfo::or_if_falsy(userCount, 0);
	 */

	// Two arguments or more, with no upper bound: only the first takes part in deduction, and the rest are a
	// pack constrained to convert to its result type rather than a run of
	// hand-written overloads. Without that constraint or_if_falsy(name, "Anonymous")
	// is ambiguous — T would have to be both std::string and char[10] —
	// which is exactly what this function's own documented example does.
	template<typename T, typename... Rest>
		requires (sizeof...(Rest) >= 1)
			&& (std::convertible_to<std::decay_t<Rest>, detail::result_t<T>> && ...)
	[[nodiscard]] constexpr detail::result_t<T> or_if_falsy(const T& v, const Rest&... rest)
	{
		using R = detail::result_t<T>;
		if (!detail::is_falsy(v)) return static_cast<R>(v);
		return detail::or_rest<R>(rest...);
	}
}
