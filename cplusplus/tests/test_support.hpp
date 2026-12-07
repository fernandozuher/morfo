#ifndef MORFO_TEST_SUPPORT_HPP
#define MORFO_TEST_SUPPORT_HPP

// Shared by the port's own tests: a loop over a list of types, and ranges that
// show how they were walked. Include after `import std;`, like morfo_test.hpp.

#include "morfo_test.hpp"

namespace support {

// Runs `f.template operator()<T>()` for each T. A failing check inside `f` has
// one __LINE__ for all the types, so the type is named here.
template<class... Ts, class F>
void for_each_type(F f)
{
    (
        [&] {
            const int before = morfo_test::checks_failed;
            f.template operator()<Ts>();
            if (morfo_test::checks_failed != before) {
                std::println(std::cerr, "  (with type {})", typeid(Ts).name());
            }
        }(),
        ...);
}

// A single-pass range, and a view: it hands out one element at a time by value
// and remembers how far the cursor went, so a test can see how much of it a
// function consumed and that it was not walked twice.
template<class T>
class one_pass : public std::ranges::view_interface<one_pass<T>> {
    struct state {
        std::vector<T> values;
        std::size_t next{};
        std::size_t begins{};
    };
    std::shared_ptr<state> state_;

public:
    explicit one_pass(std::vector<T> values)
        : state_(std::make_shared<state>(std::move(values)))
    {
    }

    class iterator {
        state* s_{};

    public:
        using iterator_concept = std::input_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;

        iterator() = default;
        explicit iterator(state* s) : s_(s) {}

        T operator*() const { return s_->values[s_->next]; }

        iterator& operator++()
        {
            ++s_->next;
            return *this;
        }

        void operator++(int) { ++*this; }

        bool operator==(std::default_sentinel_t) const { return s_->next >= s_->values.size(); }
    };

    iterator begin()
    {
        ++state_->begins;
        return iterator{state_.get()};
    }

    std::default_sentinel_t end() const { return {}; }

    // How many elements the cursor moved past.
    std::size_t position() const { return state_->next; }

    // How many times the range was started.
    std::size_t begins() const { return state_->begins; }
};

template<class T>
one_pass<T> once(std::initializer_list<T> values)
{
    return one_pass<T>{std::vector<T>(values)};
}

template<class A, class B>
bool equal(const A& a, const B& b)
{
    return std::ranges::equal(a, b);
}

} // namespace support

#endif
