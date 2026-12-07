export module morfo.io.input.file:skip_input;

import :common;
import std;

export namespace morfo
{
	// Reads and discards one whitespace-delimited token.
	//
	// Throws at end of input rather than returning quietly: skipping a token
	// that is not there means the input was shorter than the caller expected,
	// which is the same mistake reading one would be.
	void skip_input(std::istream& is = std::cin)
	{
		std::string discard;
		if (!(is >> discard))
			detail::fail_at_end_of_input("skipping a token");
	}

	void skip_input(std::size_t n, std::istream& is = std::cin)
	{
		for (std::size_t i = 0; i < n; ++i)
			skip_input(is);
	}
}
