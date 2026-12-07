export module morfo.strings:split_n;

import std;

export namespace morfo
{
	// `s` split on `sep` into **at most `n` pieces**, the last one holding
	// the rest of the string unsplit: split_n("a,b,c,d", ",", 2) gives
	// {"a", "b,c,d"}. Go's strings.SplitN is the precedent, argument
	// order included.
	//
	//   std::vector<std::string> parts = morfo::split_n(line, " ", 2);
	//
	// The standard library has no split at all: std::views::split splits
	// every separator and has no limit, so the tail has to be found again
	// and joined back by hand.
	//
	// n == 1 gives the whole string as one piece. Fewer separators than
	// n - 1 give as many pieces as there are, never padded. Empty pieces
	// are kept: "a,,b" on "," gives "a", "", "b". The separator is
	// literal text, matched left to right. An empty `sep` or n == 0
	// throws std::invalid_argument. O(len(s)).
	[[nodiscard]] constexpr std::vector<std::string> split_n(std::string_view s, std::string_view sep, std::size_t n)
	{
		if (sep.empty())
			throw std::invalid_argument("morfo::split_n: empty separator");
		if (n == 0)
			throw std::invalid_argument("morfo::split_n: n must be at least 1");

		std::vector<std::string> pieces;
		std::size_t from = 0;
		while (pieces.size() + 1 < n) {
			const std::size_t at = s.find(sep, from);
			if (at == std::string_view::npos)
				break;
			pieces.emplace_back(s.substr(from, at - from));
			from = at + sep.size();
		}
		pieces.emplace_back(s.substr(from));

		return pieces;
	}
}
