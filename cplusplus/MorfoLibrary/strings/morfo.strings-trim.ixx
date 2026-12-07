export module morfo.strings:trim;

import std;

namespace morfo::detail
{
	// The six characters std::isspace takes in the "C" locale.
	constexpr std::string_view ascii_whitespace = " \t\n\v\f\r";
}

export namespace morfo
{
	// `s` without the whitespace at both ends, as a copy.
	//
	//   std::string word = morfo::trim("  hello  ");   // "hello"
	//
	// The standard library has no trim: the idiom is find_first_not_of
	// and find_last_not_of over a string of the six characters, with the
	// npos of an all-blank string to remember.
	//
	// Whitespace is the six ASCII characters std::isspace takes in the
	// "C" locale — space, \t, \n, \v, \f, \r — and nothing else: a
	// Unicode space is not trimmed. An empty or all-blank string gives
	// the empty string. O(len(s)).
	[[nodiscard("returns a new string, and leaves what it was given as it was")]] constexpr std::string trim(std::string_view s)
	{
		const std::size_t first = s.find_first_not_of(detail::ascii_whitespace);
		if (first == std::string_view::npos)
			return {};
		const std::size_t last = s.find_last_not_of(detail::ascii_whitespace);
		return std::string(s.substr(first, last - first + 1));
	}

	// `s` without the whitespace at its start, as a copy; the same six
	// characters as trim.
	//
	//   std::string rest = morfo::trim_start("  hello  ");   // "hello  "
	[[nodiscard("returns a new string, and leaves what it was given as it was")]] constexpr std::string trim_start(std::string_view s)
	{
		const std::size_t first = s.find_first_not_of(detail::ascii_whitespace);
		if (first == std::string_view::npos)
			return {};
		return std::string(s.substr(first));
	}

	// `s` without the whitespace at its end, as a copy; the same six
	// characters as trim.
	//
	//   std::string head = morfo::trim_end("  hello  ");   // "  hello"
	[[nodiscard("returns a new string, and leaves what it was given as it was")]] constexpr std::string trim_end(std::string_view s)
	{
		const std::size_t last = s.find_last_not_of(detail::ascii_whitespace);
		if (last == std::string_view::npos)
			return {};
		return std::string(s.substr(0, last + 1));
	}
}
