export module morfo.io.output.file:println;

import :common;
import std;

export namespace morfo
{
	template<std::ranges::input_range R>
		requires stream_writable<std::ranges::range_value_t<R>>
	void println(R&& range, std::ostream& os = std::cout)
	{
		const detail::element_writer write{ os };
		for (auto&& x : range)
		{
			write(x);
			os << '\n';
		}
	}
}
