export module morfo.io.input.file:read;

import :common;
import std;

export namespace morfo
{
	template<class T = void>
	[[nodiscard("to discard a token, use skip_input")]] auto read(std::istream& is = std::cin)
	{
		if constexpr (std::is_void_v<T>)
			return detail::read_proxy{ is };
		else
			return detail::read_as<T>(is);
	}

	template<class T = void>
		requires std::is_void_v<T>
	[[nodiscard("to discard a token, use skip_input")]] auto read(std::size_t n, std::istream& is = std::cin)
	{
		return detail::read_n_proxy{ n, is };
	}

	template<stream_readable T>
	[[nodiscard("to discard a token, use skip_input")]] auto read(std::size_t n, std::istream& is = std::cin)
	{
		return std::views::iota(0uz, n)
			| std::views::transform([&is](auto) {
			return detail::read_as<T>(is);
				});
	}

	template<readable_range_container C>
	[[nodiscard("to discard a token, use skip_input")]] C read(std::size_t n, std::istream& is = std::cin)
	{
		using T = std::ranges::range_value_t<C>;
		return std::views::iota(0uz, n)
			| std::views::transform([&is](auto) { return detail::read_as<T>(is); })
			| std::ranges::to<C>();
	}

	template<stream_readable T, template<class...> class C>
		requires readable_range_container<C<T>>
	[[nodiscard("to discard a token, use skip_input")]] C<T> read(std::size_t n, std::istream& is = std::cin)
	{
		return std::views::iota(0uz, n)
			| std::views::transform([&is](auto) { return detail::read_as<T>(is); })
			| std::ranges::to<C<T>>();
	}

	// One token per type argument, returned as a destructurable tuple —
	// the morfo spelling of one `cin >> a >> b >> c` chain:
	//
	//   auto [x1, v1, x2, v2] = morfo::read<int, int, int, int>();
	//
	// Two explicit types minimum, so the single-value read<T>() overload
	// keeps its meaning. The braced initializer sequences the reads
	// strictly left to right.
	template<stream_readable T1, stream_readable T2, stream_readable... Ts>
	[[nodiscard("to discard a token, use skip_input")]] std::tuple<T1, T2, Ts...> read(std::istream& is = std::cin)
	{
		return std::tuple<T1, T2, Ts...>{
			detail::read_as<T1>(is), detail::read_as<T2>(is), detail::read_as<Ts>(is)...
		};
	}
}