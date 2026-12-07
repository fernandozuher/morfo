export module morfo.strings:repeat;

import std;

export namespace morfo
{
	// `s` written `n` times, as a new string: repeat("ab", 3) is
	// "ababab".
	//
	//   std::string rule = morfo::repeat("-", width);
	//
	// The standard library spells it std::views::repeat(s, n) |
	// std::views::join | std::ranges::to<std::string>(); std::string's
	// own (count, ch) constructor repeats a single char only.
	//
	// n == 0 gives the empty string. One allocation; a length past
	// std::string's max_size throws std::length_error, as std::string
	// itself does. O(len(s) · n).
	[[nodiscard]] constexpr std::string repeat(std::string_view s, std::size_t n)
	{
		std::string out;
		if (s.empty() || n == 0)
			return out;
		if (s.size() > out.max_size() / n)
			throw std::length_error("morfo::repeat: result too long");

		out.reserve(s.size() * n);
		for (std::size_t i = 0; i < n; ++i)
			out.append(s);
		return out;
	}
}
