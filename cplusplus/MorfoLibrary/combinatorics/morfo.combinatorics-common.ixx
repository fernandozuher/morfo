export module morfo.combinatorics:common;

import std;

namespace morfo::detail
{
	// The stepping rule for combinations: r positions held in increasing
	// order, advanced by lifting the rightmost one that still has room and
	// packing the rest tight behind it. That is lexicographic order on the
	// positions, so the input's own order is what comes out and the input
	// is never sorted.
	struct combination_stepper
	{
		struct state
		{
			std::vector<std::size_t> indices;
		};

		static bool start(state& st, std::size_t n, std::size_t r)
		{
			if (r > n)
				return false;

			st.indices.resize(r);
			std::iota(st.indices.begin(), st.indices.end(), std::size_t{ 0 });
			return true;
		}

		static bool next(state& st, std::size_t n, std::size_t r)
		{
			for (std::size_t i = r; i-- > 0;) {
				if (st.indices[i] != i + n - r) {
					++st.indices[i];
					for (std::size_t j = i + 1; j < r; ++j)
						st.indices[j] = st.indices[j - 1] + 1;
					return true;
				}
			}

			return false;
		}
	};

	// The stepping rule for permutations, which is itertools' own: a
	// permutation of all n positions plus a countdown per selected slot,
	// rotating a slot's tail when its countdown runs out. Only the first r
	// positions are ever read. Written this way rather than as
	// std::ranges::next_permutation over a selection mask because that
	// walks the *values* in sorted order, and these are selections by
	// position — a repeated element yields repeated selections, exactly as
	// itertools does.
	struct permutation_stepper
	{
		struct state
		{
			std::vector<std::size_t> indices;
			std::vector<std::size_t> cycles;
		};

		static bool start(state& st, std::size_t n, std::size_t r)
		{
			if (r > n)
				return false;

			st.indices.resize(n);
			std::iota(st.indices.begin(), st.indices.end(), std::size_t{ 0 });

			st.cycles.resize(r);
			for (std::size_t i = 0; i < r; ++i)
				st.cycles[i] = n - i;

			return true;
		}

		static bool next(state& st, std::size_t n, std::size_t r)
		{
			for (std::size_t i = r; i-- > 0;) {
				if (--st.cycles[i] == 0) {
					std::rotate(st.indices.begin() + static_cast<std::ptrdiff_t>(i),
						st.indices.begin() + static_cast<std::ptrdiff_t>(i) + 1,
						st.indices.end());
					st.cycles[i] = n - i;
				} else {
					std::swap(st.indices[i], st.indices[n - st.cycles[i]]);
					return true;
				}
			}

			return false;
		}
	};

	/*
	 * The lazy sequence both generators hand back: an input range whose
	 * elements are std::vector selections of the underlying range,
	 * produced one at a time by `Stepper`.
	 *
	 * Not a std::generator coroutine, which is the shape this would take
	 * given the choice: libc++ 22 — the standard library this port's own
	 * preset builds against, see BUILDING.md — ships no <generator>, so
	 * the type is hand-written. The contract is the coroutine's either
	 * way: nothing is computed before it is asked for, the count is
	 * C(n, r) or n!/(n-r)! and materializing it is what the caller is
	 * trying to avoid.
	 *
	 * Every dereference builds a **fresh vector**. Yielding one reused
	 * scratch buffer would be faster, and is what a hand-written
	 * enumerator usually does; it is also what makes
	 * `std::ranges::to<std::vector>` come back holding N copies of the
	 * last selection. The allocation is the price of a range that
	 * composes.
	 *
	 * The stepping state lives in the view and the iterator points at it,
	 * the way std::ranges::basic_istream_view is built: this is a
	 * single-pass range, so there is one cursor and begin() is what winds
	 * it back to the start.
	 *
	 * `V` is a view, so the factories' std::views::all leaves an lvalue
	 * argument borrowed and moves an rvalue one in. Beyond that the live
	 * space is the index state, O(n), and the one selection being handed
	 * out, O(r).
	 */
	template<class Stepper, std::ranges::random_access_range V>
		requires std::ranges::view<V> && std::ranges::sized_range<V>
	class selection_view : public std::ranges::view_interface<selection_view<Stepper, V>>
	{
	public:
		using value_type = std::vector<std::ranges::range_value_t<V>>;

		constexpr selection_view(V base, std::size_t r)
			: base_{ std::move(base) }, r_{ r }
		{
		}

		class iterator
		{
		public:
			using iterator_concept = std::input_iterator_tag;
			using value_type = std::vector<std::ranges::range_value_t<V>>;
			using difference_type = std::ptrdiff_t;

			iterator() = default;

			constexpr explicit iterator(selection_view& parent) : parent_{ &parent } {}

			constexpr value_type operator*() const { return parent_->selection(); }

			constexpr iterator& operator++()
			{
				parent_->advance();
				return *this;
			}

			constexpr void operator++(int) { ++*this; }

			constexpr bool operator==(std::default_sentinel_t) const { return parent_->done_; }

		private:
			selection_view* parent_ = nullptr;
		};

		constexpr iterator begin()
		{
			done_ = !Stepper::start(state_, std::ranges::size(base_), r_);
			return iterator{ *this };
		}

		constexpr std::default_sentinel_t end() const noexcept { return {}; }

	private:
		// Not const: V may be a view that only iterates when not const,
		// such as a drop_while over a vector, which the constraints admit.
		constexpr value_type selection()
		{
			value_type picked;
			picked.reserve(r_);
			for (std::size_t i = 0; i < r_; ++i)
				picked.push_back(base_[static_cast<std::ranges::range_difference_t<V>>(
					state_.indices[i])]);

			return picked;
		}

		constexpr void advance()
		{
			done_ = !Stepper::next(state_, std::ranges::size(base_), r_);
		}

		V base_;
		std::size_t r_ = 0;
		typename Stepper::state state_{};
		bool done_ = true;
	};

	// Shared by both factories: r is signed so that a negative one is a
	// value the function can see and reject, rather than a std::size_t
	// that wrapped into "larger than the input" and quietly yielded
	// nothing.
	constexpr std::size_t checked_r(std::ptrdiff_t r, const char* who)
	{
		if (r < 0)
			throw std::invalid_argument(std::format("morfo::{}: r is {}, must not be negative", who, r));

		return static_cast<std::size_t>(r);
	}
}
