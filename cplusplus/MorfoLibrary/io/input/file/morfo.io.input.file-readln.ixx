export module morfo.io.input.file:readln;

import :common;
import std;

export namespace morfo
{
	template<class T = void>
		requires std::is_void_v<T>
	[[nodiscard("to discard a line, use skip_input_ln")]] auto readln(std::istream& is = std::cin)
	{
		return detail::readln_proxy{ detail::next_line(is) };
	}

	template<readable_range_container C>
	[[nodiscard("to discard a line, use skip_input_ln")]] C readln(std::istream& is = std::cin)
	{
		return detail::split_line_as<C>(detail::next_line(is));
	}

	template<stream_readable T, template<class...> class C>
		requires readable_range_container<C<T>>
	[[nodiscard("to discard a line, use skip_input_ln")]] C<T> readln(std::istream& is = std::cin)
	{
		return detail::split_line_as<C<T>>(detail::next_line(is));
	}

	// The lazy result of readln<T>(): the line's tokens, parsed as they are
	// reached rather than up front.
	//
	// It carries its own iterator rather than std::istream_iterator<T>,
	// which ends the range on any extraction failure and reports nothing —
	// readln<int>() over "1 2 x 4" would yield {1, 2} where the eager
	// readln<vector<int>>() over the same line throws. Both throw, which
	// is the error contract docs/modules/io-input.md fixes for every port.
	template<stream_readable T>
	class line_view : public std::ranges::view_interface<line_view<T>>
	{
		// The line, and how far into it the tokens have been handed out.
		struct state
		{
			std::string line;
			std::size_t at{};
			detail::line_tokens tokens;
		};

		// Shared, so that a copy of the view goes on where this one is.
		std::shared_ptr<state> state_;

	public:
		explicit line_view(std::string line)
			: state_(std::make_shared<state>(std::move(line)))
		{
		}

		class iterator
		{
			// Null once the line is exhausted, which is what compares
			// equal to the sentinel.
			state* state_{ nullptr };
			T value_{};

		public:
			using iterator_concept = std::input_iterator_tag;
			using value_type = T;
			using difference_type = std::ptrdiff_t;

			iterator() = default;

			explicit iterator(state& of) : state_(&of)
			{
				++*this;
			}

			const T& operator*() const { return value_; }

			// Takes the whole token first and parses it separately, so
			// that a token which does not parse is an error rather than a
			// quiet end of range.
			iterator& operator++()
			{
				const std::string_view token{ state_->tokens.next(state_->line, state_->at) };
				if (token.empty()) {
					state_ = nullptr;
					return *this;
				}
				value_ = detail::parse_token<T>(token);
				return *this;
			}

			void operator++(int) { ++*this; }

			bool operator==(std::default_sentinel_t) const { return state_ == nullptr; }
		};

		iterator begin() { return iterator{ *state_ }; }

		std::default_sentinel_t end() const { return std::default_sentinel; }
	};

	template<stream_readable T>
	[[nodiscard("to discard a line, use skip_input_ln")]] auto readln(std::istream& is = std::cin)
	{
		return line_view<T>{detail::next_line(is)};
	}
}