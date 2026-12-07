export module morfo.strings:count_substring;

import std;

export namespace morfo
{
	// How many non-overlapping times `sub` occurs in `s`, scanning left to
	// right.
	//
	//   std::size_t hits = morfo::count_substring(line, "ab");
	//
	// The standard library has std::ranges::search and std::string::find
	// and no count: the fold is a find loop whose cursor advance is the
	// trap — `at + 1` counts overlaps, `at + sub.size()` does not, and
	// neither reads as a count. count_substring("aaa", "aa") is 1, the
	// same answer Python's str.count, Go's strings.Count and Rust's
	// matches(...).count() give.
	//
	// An empty `sub` is **0**, not s.size() + 1. The empty string does
	// occur between every pair of characters, and Go and Python answer
	// with that count; it is a number no caller has ever wanted, and one
	// that turns an empty needle into a large answer rather than no
	// answer.
	//
	// The unit is `char` — the host's own string element, never a
	// grapheme and never a code point. std::string_view takes
	// std::string, a string literal and a view alike, and nothing is
	// copied.
	[[nodiscard]] constexpr std::size_t count_substring(std::string_view s, std::string_view sub) noexcept
	{
		if (sub.empty())
			return 0;

		std::size_t found = 0;
		for (std::size_t at = s.find(sub); at != std::string_view::npos;
			at = s.find(sub, at + sub.size()))
			++found;

		return found;
	}
}
