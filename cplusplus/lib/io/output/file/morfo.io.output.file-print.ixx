export module morfo.io.output.file:print;

import :common;
import std;

export namespace morfo
{
	template<std::ranges::input_range R>
		requires stream_writable<std::ranges::range_value_t<R>>
	void print(R&& range, std::string_view sep = " ", std::ostream& os = std::cout)
	{
		const detail::element_writer write{ os };
		bool first{ true };
		for (auto&& x : range)
		{
			if (!first)
				os << sep;
			write(x);
			first = false;
		}
		os << '\n';
	}
}
