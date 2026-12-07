export module morfo.math:mod_pow;

import std;

namespace morfo::detail
{
	template<class T>
	concept mod_pow_integer = std::integral<T> && !std::same_as<T, bool> && sizeof(T) <= 8;
}

export namespace morfo
{
	// base raised to exp, modulo mod, without ever building the power:
	// square and multiply, taking the remainder after every product.
	//
	//   long long ways = morfo::mod_pow(3LL, 200LL, 1'000'000'007LL);
	//
	// The standard library has no modular power, and the loop written at
	// the call site is right only while mod² fits the type — for 64 bits,
	// only below 2³². Here every product is taken in unsigned __int128,
	// so any mod the type holds is safe: a 64-bit hash modulus as well
	// as 10⁹+7.
	//
	// The result is always in [0, mod): a negative base is reduced
	// first, so mod_pow(-2, 3, 5) is 2, Python's answer, not -3.
	// exp == 0 gives 1 % mod. The result type is the common type of base
	// and mod, which holds it, since the result is below mod; exp may be
	// any integer type of its own.
	//
	// Preconditions mod >= 1 and exp >= 0; outside them the behaviour is
	// undefined, as for the C port. Operands up to 64 bits: a 128-bit
	// operand has no wider type to multiply in. O(log exp)
	// multiplications, O(1) space.
	template<detail::mod_pow_integer B, detail::mod_pow_integer E, detail::mod_pow_integer M>
	[[nodiscard]] constexpr std::common_type_t<B, M> mod_pow(B base, E exp, M mod) noexcept
	{
		__extension__ using wide = unsigned __int128;
		__extension__ using signed_wide = __int128;

		const auto m = static_cast<wide>(mod);
		auto r = static_cast<signed_wide>(base) % static_cast<signed_wide>(m);
		if (r < 0)
			r += static_cast<signed_wide>(m);

		auto b = static_cast<wide>(r);
		auto e = static_cast<std::make_unsigned_t<E>>(exp);
		wide result = 1 % m;
		while (e != 0) {
			if (e & 1u)
				result = result * b % m;
			b = b * b % m;
			e >>= 1;
		}

		return static_cast<std::common_type_t<B, M>>(result);
	}
}
