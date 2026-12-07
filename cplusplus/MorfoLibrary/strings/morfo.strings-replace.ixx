export module morfo.strings:replace;

import std;

export namespace morfo
{
	// Every occurrence of `old` in `s` replaced by `nw`, as a new string:
	// replace_all("hello", "l", "L") is "heLLo".
	//
	//   std::string out = morfo::replace_all(line, "\t", "    ");
	//
	// std::string::replace replaces a range and searches nothing, so the
	// idiom is a find loop whose cursor advance is the trap — resuming at
	// `at + 1` instead of after the replacement loops for ever once `nw`
	// contains `old` — or a views::split and join_with pipeline.
	//
	// Matching is literal and ordinal, never a pattern. Overlapping
	// matches are scanned left to right, resuming after each
	// replacement, as every host's replace does: replace_all("aaa",
	// "aa", "b") is "ba". An empty `old` throws std::invalid_argument.
	// O(len(s) · len(old)) worst case.
	[[nodiscard("returns a new string, and leaves what it was given as it was")]] constexpr std::string replace_all(std::string_view s, std::string_view old, std::string_view nw)
	{
		if (old.empty())
			throw std::invalid_argument("morfo::replace_all: empty old");

		std::string out;
		out.reserve(s.size());
		std::size_t from = 0;
		for (std::size_t at = s.find(old); at != std::string_view::npos; at = s.find(old, from)) {
			out.append(s.substr(from, at - from));
			out.append(nw);
			from = at + old.size();
		}
		out.append(s.substr(from));

		return out;
	}

	// The first occurrence of `old` in `s` replaced by `nw`, as a new
	// string, or a copy of `s` where there is none: replace_first("hello",
	// "l", "L") is "heLlo". Literal and ordinal, as replace_all; an empty
	// `old` throws std::invalid_argument. O(len(s) · len(old)) worst case.
	//
	//   std::string out = morfo::replace_first(line, ":", " = ");
	[[nodiscard("returns a new string, and leaves what it was given as it was")]] constexpr std::string replace_first(std::string_view s, std::string_view old, std::string_view nw)
	{
		if (old.empty())
			throw std::invalid_argument("morfo::replace_first: empty old");

		const std::size_t at = s.find(old);
		if (at == std::string_view::npos)
			return std::string(s);

		std::string out;
		out.reserve(s.size() - old.size() + nw.size());
		out.append(s.substr(0, at));
		out.append(nw);
		out.append(s.substr(at + old.size()));
		return out;
	}
}
