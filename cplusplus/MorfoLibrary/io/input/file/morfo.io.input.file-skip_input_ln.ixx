export module morfo.io.input.file:skip_input_ln;

import :common;
import std;

export namespace morfo
{
	// Reads and discards the next non-blank line. Throws at end of input,
	// as skip_input does.
	void skip_input_ln(std::istream& is = std::cin)
	{
		(void)detail::next_line(is);
	}
}
