export module morfo.io.output.file:common;

import std;

// Inside `morfo`, not at global scope: this concept constrains morfo's own
// public templates, so it is part of the interface and is exported, but
// `import morfo;` must not inject a name into the consumer's own namespace.
export namespace morfo
{
	template<class T>
	concept stream_writable = requires(std::ostream & os, const T & value) { os << value; };
}

namespace morfo::detail
{
	// Room for any T that std::to_chars writes in fixed notation: a sign,
	// then either every digit of the largest value, or "0." and the zeros of
	// the smallest subnormal (2 to the min_exponent - digits, so that many
	// times log10 of 2) with the digits that tell it from its neighbours.
	template<std::floating_point T>
	inline constexpr std::size_t fixed_text_size = [] {
		using limits = std::numeric_limits<T>;
		const int whole{ limits::max_exponent10 + 1 };
		const int fraction{ (limits::digits - limits::min_exponent) * 30103 / 100000 + 1 + limits::max_digits10 };
		return static_cast<std::size_t>(std::max(whole, fraction) + 8);
	}();

	// Whether std::to_chars writes a long double with the long double's own
	// digits. libc++'s converts to double first: where long double is wider
	// (x86-64 and ARM Linux), 1 + 2^-63 comes out as "1" and anything past
	// the largest double as "inf". Asked once.
	inline bool to_chars_keeps_long_double()
	{
		static const bool keeps{ [] {
			std::array<char, 64> text;
			const auto [end, ec] = std::to_chars(text.data(), text.data() + text.size(),
				std::nextafter(1.0L, 2.0L), std::chars_format::fixed);
			return ec == std::errc{} && std::string_view{ text.data(), end } != "1";
		}() };
		return keeps;
	}

	// A finite long double as the fewest digits printf needs for strtold to
	// read the same value back, laid out with no exponent: what to_chars
	// writes where it keeps the type. A count of digits that reads back, so
	// does every larger one, hence the bisection. Only the digits and the
	// exponent are taken from printf's text, whatever the C locale's decimal
	// point is.
	//
	// From 2 to the number of mantissa bits on, every value is a whole
	// number and to_chars writes all of its digits, as printf's %.0Lf does:
	// the double nearest 1e23 is 99999999999999991611392, not a 1 and zeros.
	inline std::string shortest_fixed(const long double value)
	{
		if (std::fabs(value) >= std::ldexp(1.0L, std::numeric_limits<long double>::digits))
		{
			std::string whole(static_cast<std::size_t>(std::snprintf(nullptr, 0, "%.0Lf", value)), '\0');
			std::snprintf(whole.data(), whole.size() + 1, "%.0Lf", value);
			return whole;
		}

		std::array<char, 64> scientific;
		const auto written{ [&](const int digits) {
			std::snprintf(scientific.data(), scientific.size(), "%.*Le", digits - 1, value);
		} };
		int low{ 1 };
		int high{ std::numeric_limits<long double>::max_digits10 };
		while (low < high)
		{
			const int middle{ low + (high - low) / 2 };
			written(middle);
			if (std::strtold(scientific.data(), nullptr) == value)
				high = middle;
			else
				low = middle + 1;
		}
		written(low);

		std::string_view text{ scientific.data() };
		std::string out;
		if (text.front() == '-')
		{
			out += '-';
			text.remove_prefix(1);
		}
		const std::size_t mark{ text.find('e') };
		std::string digits;
		for (const char c : text.substr(0, mark))
			if (c >= '0' && c <= '9')
				digits += c;
		std::string_view power{ text.substr(mark + 1) };
		if (power.front() == '+')
			power.remove_prefix(1);
		int exponent{};
		std::from_chars(power.data(), power.data() + power.size(), exponent);

		const int count{ static_cast<int>(digits.size()) };
		if (exponent < 0)
		{
			out += "0.";
			out.append(static_cast<std::size_t>(-exponent - 1), '0');
			out += digits;
		}
		else if (exponent >= count - 1)
		{
			out += digits;
			out.append(static_cast<std::size_t>(exponent - (count - 1)), '0');
		}
		else
		{
			out.append(digits, 0, static_cast<std::size_t>(exponent + 1));
			out += '.';
			out.append(digits, static_cast<std::size_t>(exponent + 1));
		}
		return out;
	}

	// Writes the elements of one print or println call.
	//
	// A floating-point element goes out as the shortest decimal text that
	// reads back as the same value, with no exponent. `os << x` alone
	// writes six significant digits, and 1234567.0 comes out as
	// 1.23457e+06. A caller who has set the stream's own float format, its
	// precision or its locale has asked for that, and is obeyed; the choice
	// is made once, when the call begins.
	class element_writer
	{
	public:
		explicit element_writer(std::ostream& os) :
			os_{ os },
			shortest_{ (os.flags() & float_flags) == 0 && os.precision() == 6 &&
				os.getloc() == std::locale::classic() }
		{
		}

		template<class T>
		void operator()(const T& value) const
		{
			if constexpr (std::floating_point<T>)
			{
				if (shortest_)
				{
					if constexpr (std::numeric_limits<T>::digits > std::numeric_limits<double>::digits)
					{
						if (std::isfinite(value) && !to_chars_keeps_long_double())
						{
							os_ << shortest_fixed(value);
							return;
						}
					}
					std::array<char, fixed_text_size<T>> text;
					const auto [end, ec] = std::to_chars(text.data(), text.data() + text.size(),
						value, std::chars_format::fixed);
					if (ec == std::errc{})
					{
						// Through `<<`, so a width the caller set still applies.
						os_ << std::string_view{ text.data(), end };
						return;
					}
				}
			}
			os_ << value;
		}

	private:
		static constexpr std::ios_base::fmtflags float_flags{ std::ios_base::floatfield |
			std::ios_base::showpos | std::ios_base::showpoint | std::ios_base::uppercase };

		std::ostream& os_;
		bool shortest_;
	};
}
