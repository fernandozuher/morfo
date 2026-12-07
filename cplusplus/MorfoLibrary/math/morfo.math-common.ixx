export module morfo.math:common;

import std;

namespace morfo::detail
{
	template<class T>
	concept gcd_integer = std::integral<T> && !std::same_as<T, bool>;

	// The binary steps gcd and lcm fold. std::gcd and std::lcm are not
	// used: both carry a precondition that every operand's absolute value
	// be representable in the result type, which the type's minimum is
	// not, so feeding them a range containing it is undefined behaviour
	// with no diagnostic. These reproduce the same results while staying
	// defined there, in the same shape as the C and Rust ports.
	template<gcd_integer T>
	constexpr T gcd2(T a, T b)
	{
		while (b != 0) {
			T r{};
			if constexpr (std::is_signed_v<T>) {
				// min % -1 overflows the divide instruction and raises
				// SIGFPE, though the mathematical remainder is 0.
				r = b == T{-1} ? T{0} : static_cast<T>(a % b);
			} else {
				r = static_cast<T>(a % b);
			}
			a = b;
			b = r;
		}

		if constexpr (std::is_signed_v<T>) {
			// -min is undefined, so a gcd of min keeps its own value.
			return a < 0 && a != std::numeric_limits<T>::min() ? static_cast<T>(-a) : a;
		} else {
			return a;
		}
	}

	// Divides by the gcd before multiplying, keeping the intermediate as
	// small as the math allows.
	//
	// A true lcm outside T is not an error: "the lcm exceeds the range, so
	// nothing divides it" is an ordinary, correct path for the problems
	// this library is written for. Plain `*` would be signed overflow, so
	// __builtin_mul_overflow supplies the wrapped product instead, which
	// is defined and matches the C, Go, Java, C# and Rust ports. The
	// overflow flag is therefore deliberately discarded.
	template<gcd_integer T>
	constexpr T lcm2(T a, T b)
	{
		if (a == 0 || b == 0) {
			return T{0};
		}

		T m{};
		(void)__builtin_mul_overflow(static_cast<T>(a / gcd2(a, b)), b, &m);

		if constexpr (std::is_signed_v<T>) {
			return m < 0 && m != std::numeric_limits<T>::min() ? static_cast<T>(-m) : m;
		} else {
			return m;
		}
	}
}
