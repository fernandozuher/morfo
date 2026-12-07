export module morfo.io.input.file:common;

import std;

// These concepts constrain morfo's own public templates, so they are part
// of the interface and are exported — but inside `morfo`, not at global
// scope. At global scope `import morfo;` would inject them into the
// consumer's own namespace, which is not something a library gets to do.
export namespace morfo
{
	template<class T>
	concept stream_readable = requires(std::istream & is, T & value) { is >> value; };
}

// Forward-declared so readable_range_container below can name it. Not
// exported, and neither is its definition further down: `detail` is the
// library's own, reached through the exported templates and never by name.
namespace morfo::detail
{
	template<stream_readable T>
	T read_as(std::istream& is);
}

export namespace morfo
{
	template<class C>
	concept readable_range_container =
		!stream_readable<C> &&
		stream_readable<std::ranges::range_value_t<C>> &&
		requires(std::size_t n, std::istream & is) {
			std::ranges::to<C>(
				std::views::iota(0uz, n)
				| std::views::transform([&is](auto) {
					return morfo::detail::read_as<std::ranges::range_value_t<C>>(is);
					}));
		};
}

namespace morfo::detail
{
	// The integer types read as a number of digits. A character type is read
	// as one character and a bool as the stream reads it, both by `>>`.
	template<class T>
	concept integer_token = std::integral<T> && !std::same_as<T, bool> && !std::same_as<T, char> &&
		!std::same_as<T, signed char> && !std::same_as<T, unsigned char> && !std::same_as<T, wchar_t> &&
		!std::same_as<T, char8_t> && !std::same_as<T, char16_t> && !std::same_as<T, char32_t>;

	// The types whose token has a grammar of morfo's own, the same in every
	// port: see docs/modules/io-input.md.
	template<class T>
	concept number_token = integer_token<T> || std::floating_point<T>;

	constexpr bool is_decimal_digit(char c) { return c >= '0' && c <= '9'; }

	// Whether `text` is `word`, letter for letter, in either case.
	constexpr bool is_word(std::string_view text, std::string_view word)
	{
		return std::ranges::equal(text, word, [](char a, char b) { return (a | 0x20) == b; });
	}

	// What a floating-point token may be: an optional sign, then decimal
	// digits with an optional fraction and exponent, or inf, infinity or nan
	// in any case.
	//
	//     [+-]? ( digits [ . [digits] ] | . digits ) ( [eE] [+-]? digits )?
	//
	// from_chars and strtold take more than that, "nan(chars)" for one.
	constexpr bool is_floating_token(std::string_view token)
	{
		if (token.starts_with('+') || token.starts_with('-'))
			token.remove_prefix(1);
		if (is_word(token, "inf") || is_word(token, "infinity") || is_word(token, "nan"))
			return true;

		const auto digits = [&token] {
			std::size_t count = 0;
			while (!token.empty() && is_decimal_digit(token.front())) {
				token.remove_prefix(1);
				count++;
			}
			return count;
		};
		std::size_t in_the_number = digits();
		if (token.starts_with('.')) {
			token.remove_prefix(1);
			in_the_number += digits();
		}
		if (in_the_number == 0)
			return false;
		if (token.starts_with('e') || token.starts_with('E')) {
			token.remove_prefix(1);
			if (token.starts_with('+') || token.starts_with('-'))
				token.remove_prefix(1);
			if (digits() == 0)
				return false;
		}
		return token.empty();
	}

	// Of a decimal token that from_chars found out of range: whether it is
	// past the largest value, the other case being under the smallest. The
	// sign of its exponent tells, counted from the first digit that is not
	// zero: "0.00001e400" is 1e395.
	constexpr bool is_past_the_largest(std::string_view token)
	{
		const std::size_t e = token.find_first_of("eE");
		const std::string_view number = token.substr(0, e);
		const std::size_t point = std::min(number.find('.'), number.size());
		const std::size_t first = number.find_first_not_of("-0.");
		if (first == std::string_view::npos)
			return false;
		const auto leading = first < point
			? static_cast<long long>(point - first) - 1
			: -static_cast<long long>(first - point);

		long long exponent = 0;
		if (e != std::string_view::npos) {
			std::string_view written = token.substr(e + 1);
			if (written.starts_with('+'))
				written.remove_prefix(1);
			// An exponent too long for a long long decides by its sign alone.
			if (std::from_chars(written.data(), written.data() + written.size(), exponent).ec != std::errc{})
				return !written.starts_with('-');
		}
		return leading + exponent >= 0;
	}

	// The token as an integer: an optional sign and decimal digits, the '-'
	// for a signed type only, and a value the type holds.
	template<integer_token T>
	std::optional<T> number_from(std::string_view token)
	{
		// from_chars takes the '-' and not the '+'.
		if (token.size() > 1 && token.front() == '+' && is_decimal_digit(token[1]))
			token.remove_prefix(1);
		const char* const last = token.data() + token.size();
		T value{};
		const auto [end, error] = std::from_chars(token.data(), last, value, 10);
		if (error != std::errc{} || end != last)
			return std::nullopt;
		return value;
	}

	// The token as a floating-point value. A number past the largest value
	// is out of range, as an integer is; one under the smallest rounds to
	// zero, as any decimal rounds to the nearest value there is. from_chars
	// reports both as out of range, and the two libraries disagree on what
	// they leave in the value then.
	template<std::floating_point T>
	std::optional<T> number_from(std::string_view token)
	{
		if (!is_floating_token(token))
			return std::nullopt;
		if (token.front() == '+')
			token.remove_prefix(1);

		T value{};
		if constexpr (requires(const char* at, T & out) { std::from_chars(at, at, out); }) {
			const char* const last = token.data() + token.size();
			const auto [end, error] = std::from_chars(token.data(), last, value);
			if (error == std::errc::result_out_of_range) {
				if (is_past_the_largest(token))
					return std::nullopt;
				value = token.front() == '-' ? -T{} : T{};
			}
			else if (error != std::errc{} || end != last)
				return std::nullopt;
		}
		else {
			// libc++ has no from_chars for long double. strtold answers an
			// infinity past the largest value, and reads by the C locale,
			// where a decimal point other than '.' stops it short.
			const std::string text{ token };
			char* end{};
			value = std::strtold(text.c_str(), &end);
			if (end != text.c_str() + text.size())
				return std::nullopt;
			if (std::isinf(value) && !is_word(text.substr(text.front() == '-'), "inf")
				&& !is_word(text.substr(text.front() == '-'), "infinity"))
				return std::nullopt;
		}
		return value;
	}

	// Whether numbers are read from `is` by morfo's grammar. A caller who set
	// the stream's base (`is >> std::hex`) or its locale asked for that
	// reading and gets it from `>>`, as print obeys a stream whose float
	// format was set.
	inline bool reads_plain_numbers(const std::istream& is)
	{
		return (is.flags() & std::ios_base::basefield) == std::ios_base::dec
			&& is.getloc() == std::locale::classic();
	}

	// What a read that fails throws: a std::runtime_error, the input being a
	// condition of the run and not a bug of the caller's. One wording, with
	// the token where morfo holds it, and the end of input told apart.
	[[noreturn]] inline void fail_at_end_of_input(std::string_view doing)
	{
		throw std::runtime_error(std::format("morfo: end of input while {}", doing));
	}

	[[noreturn]] inline void fail_to_parse(std::string_view token)
	{
		throw std::runtime_error(std::format("morfo: cannot parse \"{}\" from input", token));
	}

	// For a token the stream's own `>>` read: what it took of the token is
	// gone from the stream, so there is no token to name.
	[[noreturn]] inline void fail_to_parse_a_token()
	{
		throw std::runtime_error("morfo: cannot parse a token from input");
	}

	template<stream_readable T>
	T read_as(std::istream& is)
	{
		if constexpr (number_token<T>)
		{
			// The whole token, then the grammar: `>>` into a number takes
			// what the standard library's num_get takes, which differs
			// between libraries ("0x10" as a double) and from the other
			// ports ("-1" as an unsigned, "inf").
			if (reads_plain_numbers(is))
			{
				std::string token;
				if (!(is >> token))
				{
					// A string is refused at the end of input, and where the
					// caller unset skipws before a space.
					if (is.eof())
						fail_at_end_of_input("reading a token");
					fail_to_parse_a_token();
				}
				if (const auto value = number_from<T>(token))
					return *value;
				fail_to_parse(token);
			}
		}

		// num_get reads to the end of input in the middle of a token it then
		// refuses ("2" as a bool, with nothing after it), so for what it reads
		// the end is looked for before the token: the whitespace `>>` would
		// skip is skipped, and what is left is nothing or a token.
		constexpr bool by_num_get = number_token<T> || std::same_as<T, bool>;
		const bool end_looked_for = by_num_get && (is.flags() & std::ios_base::skipws) != 0;
		if (end_looked_for && (!(is >> std::ws) || is.peek() == std::char_traits<char>::eof()))
		{
			// Left failed, as `>>` leaves a stream it found empty.
			is.setstate(std::ios_base::failbit);
			fail_at_end_of_input("reading a token");
		}

		if (T x; is >> x)
		{
			// `>>` stops at the first character it cannot use, so "1.5" read as
			// an int would give 1 and leave ".5" behind; what follows a number
			// decides that the token as a whole did not parse.
			if constexpr (by_num_get)
			{
				const auto next = is.peek();
				if (next != std::char_traits<char>::eof() && std::isspace(static_cast<unsigned char>(next)) == 0)
					fail_to_parse_a_token();
			}
			return x;
		}
		if (!end_looked_for && is.eof())
			fail_at_end_of_input("reading a token");
		fail_to_parse_a_token();
	}

	// What read() gives when no type is named: the declaration names it,
	// `int n = morfo::read();`, and the token is read when the proxy
	// converts. The conversion takes an rvalue, so it happens where the
	// proxy is made: kept in a variable, a proxy would read another token
	// at each conversion.
	struct read_proxy
	{
		std::istream& is;
		template<stream_readable T>
		operator T() && { return read_as<T>(is); }
	};

	// As read_proxy, for read(n): `std::vector<int> v = morfo::read(n);`.
	struct read_n_proxy
	{
		std::size_t n;
		std::istream& is;

		template<class C>
			requires readable_range_container<C>
		operator C() &&
		{
			using T = std::ranges::range_value_t<C>;
			return std::views::iota(0uz, n)
				| std::views::transform([this](auto) { return read_as<T>(is); })
				| std::ranges::to<C>();
		}
	};

	// Reads the next non-blank line, skipping leading whitespace first.
	//
	// std::getline's result is checked here, for every readln form: at the
	// end of input each throws, where an unchecked getline hands back an
	// empty line, and an empty container, forever.
	inline std::string next_line(std::istream& is)
	{
		std::string line;
		if (!std::getline(is >> std::ws, line))
			fail_at_end_of_input("reading a line");
		return line;
	}

	// The whitespace-delimited tokens of a line, one at a time, as views of
	// it. Whitespace is the global locale's, which is what a stream made to
	// split the line would go by.
	class line_tokens
	{
	public:
		line_tokens() : classes_{ &std::use_facet<std::ctype<char>>(locale_) } {}

		// The token of `line` at or after `at`, which is left just past it.
		// Empty when the line holds no more.
		std::string_view next(std::string_view line, std::size_t& at) const
		{
			const char* const last = line.data() + line.size();
			const char* const first = classes_->scan_not(std::ctype_base::space, line.data() + at, last);
			const char* const end = classes_->scan_is(std::ctype_base::space, first, last);
			at = static_cast<std::size_t>(end - line.data());
			return { first, end };
		}

	private:
		// Held so that the facet outlives a change of the global locale.
		std::locale locale_;
		const std::ctype<char>* classes_;
	};

	// Parses one already-extracted token as T, rejecting both a failed
	// extraction and a token only partly consumed — "12x" must not read
	// as 12. Shared by split_line_as and line_view so that the eager and
	// lazy readln forms fail on the same tokens with the same message.
	//
	// A number is read from the view and a string is the view's text; only
	// a type of the caller's own goes through a stream of its own.
	template<stream_readable T>
	T parse_token(std::string_view token)
	{
		if constexpr (number_token<T>)
		{
			if (const auto value = number_from<T>(token))
				return *value;
		}
		else if constexpr (std::same_as<T, std::string>)
		{
			if (!token.empty())
				return std::string{ token };
		}
		else
		{
			std::istringstream one{ std::string{ token } };
			T value;
			if ((one >> value) && (one >> std::ws).eof())
				return value;
		}
		fail_to_parse(token);
	}

	// Parses every whitespace-delimited token of `line` as T.
	//
	// Not an istream_iterator subrange: that stops at the first token that
	// fails to extract and reports nothing, so readln<vector<int>>() on
	// "1 2 x 4" would be {1, 2} where read<int>() on the same token throws.
	// Both throw.
	template<class C>
		requires readable_range_container<C>
	C split_line_as(std::string_view line)
	{
		using T = std::ranges::range_value_t<C>;

		const line_tokens tokens;
		std::vector<T> values;
		std::size_t at{};
		for (std::string_view token; !(token = tokens.next(line, at)).empty(); ) {
			values.push_back(parse_token<T>(token));
		}

		// Moved, not copied: ranges::to takes the convertible-to-C fast
		// path when C is vector<T>, and from an lvalue that path is a
		// copy of every element. The move makes the common C = vector<T>
		// case a pointer steal; every other C converts as before.
		return std::move(values) | std::ranges::to<C>();
	}

	// What readln() gives when no container is named. It holds the line,
	// read already, so it converts as often as it is asked to.
	struct readln_proxy
	{
		std::string line;

		template<class C>
			requires readable_range_container<C>
		operator C() const
		{
			return split_line_as<C>(line);
		}
	};
}