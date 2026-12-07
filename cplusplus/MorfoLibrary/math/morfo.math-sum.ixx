export module morfo.math:sum;

import std;

namespace morfo::detail
{
	template<class T>
	concept number = (std::integral<T> || std::floating_point<T>) && !std::same_as<T, bool>;

	// The true sum as non-overlapping floats (Shewchuk's expansion, the
	// method of Python's math.fsum).
	template<std::floating_point F>
	class exact_sum
	{
	public:
		constexpr void add(F x)
		{
			if (has_special_) {
				special_ += x;
				return;
			}
			if (!std::isfinite(x)) {
				special_ = x;
				has_special_ = true;
				return;
			}
			std::size_t kept = 0;
			for (F y : partials_) {
				if (magnitude(x) < magnitude(y))
					std::swap(x, y);
				const F hi = x + y;
				if (!std::isfinite(hi)) {
					special_ = hi;
					has_special_ = true;
					return;
				}
				const F lo = y - (hi - x);
				if (lo != F{})
					partials_[kept++] = lo;
				x = hi;
			}
			partials_.resize(kept);
			partials_.push_back(x);
		}

		// The sum rounded to F, and what was left below it: its sign is
		// the side the true value lies on.
		constexpr F rounded(F& below) const
		{
			below = F{};
			if (has_special_)
				return special_;
			std::size_t n = partials_.size();
			if (n == 0)
				return F{};
			F hi = partials_[--n];
			F lo{};
			while (n > 0) {
				const F x = hi;
				const F y = partials_[--n];
				hi = x + y;
				lo = y - (hi - x);
				if (lo != F{})
					break;
			}
			below = lo;
			// Rounding hi found a tie, and what lies below it breaks the tie.
			if (n > 0 && ((lo < F{} && partials_[n - 1] < F{}) || (lo > F{} && partials_[n - 1] > F{}))) {
				const F y = lo * 2;
				const F x = hi + y;
				if (y == x - hi)
					hi = x;
			}
			return hi;
		}

	private:
		// std::abs of a float is no constant in every library.
		static constexpr F magnitude(F x) { return x < F{} ? -x : x; }

		std::vector<F> partials_;
		F special_{};
		bool has_special_ = false;
	};

	// float is summed in double and rounded once more at the end. Rounding
	// twice goes wrong beside the midpoint of two floats, so the double is
	// first rounded to odd: where something was left below it and its last
	// bit is even, it moves one step toward the true value. A double whose
	// last bit is odd is never a midpoint of two floats, and stays.
	template<std::floating_point T, std::ranges::input_range R>
	constexpr T exact_fold(R&& range)
	{
		if constexpr (sizeof(T) < sizeof(double)) {
			exact_sum<double> exact;
			for (auto&& v : range)
				exact.add(static_cast<double>(static_cast<T>(v)));
			double below{};
			double hi = exact.rounded(below);
			if (below != 0.0 && std::isfinite(hi) && (std::bit_cast<std::uint64_t>(hi) & 1u) == 0)
				hi = std::nextafter(hi, below > 0.0 ? std::numeric_limits<double>::infinity()
				                                    : -std::numeric_limits<double>::infinity());
			return static_cast<T>(hi);
		} else {
			exact_sum<T> exact;
			for (auto&& v : range)
				exact.add(static_cast<T>(v));
			T below{};
			return exact.rounded(below);
		}
	}
}

export namespace morfo
{
	// The sum of an already materialized range of numbers. Integers are a
	// left fold; floats are summed exactly, the true sum rounded once, so
	// 0.1, 0.2 and 0.3 sum to 0.6. A total past the type's range gives an
	// infinity, as a plain loop does.
	//
	//   auto total = morfo::sum(prices);
	//
	// Empty input returns 0. Does not widen: the result is the range's
	// element type. Widen by converting the range first, or call fold_left
	// directly with a wider seed.
	// See docs/modules/math.md.
	template<std::ranges::input_range R>
		requires detail::number<std::ranges::range_value_t<R>>
	[[nodiscard]] constexpr std::ranges::range_value_t<R> sum(R&& range)
	{
		using T = std::ranges::range_value_t<R>;
		if constexpr (std::floating_point<T>)
			return detail::exact_fold<T>(range);
		else
			return std::ranges::fold_left(range, T{}, std::plus<>{});
	}
}
