// combinations and permutations as lazy, single-pass views, against a small
// reference that enumerates positions by plain recursion, written apart from
// the steppers.
import std;
import morfo;

#include "test_support.hpp"

using support::for_each_type;

namespace {

using positions = std::vector<std::vector<std::size_t>>;

void ref_combinations(std::size_t n, std::size_t r, std::size_t first, std::vector<std::size_t>& picked, positions& out)
{
    if (picked.size() == r) {
        out.push_back(picked);
        return;
    }
    for (std::size_t i = first; i < n; ++i) {
        picked.push_back(i);
        ref_combinations(n, r, i + 1, picked, out);
        picked.pop_back();
    }
}

void ref_permutations(std::size_t n, std::size_t r, std::vector<bool>& used, std::vector<std::size_t>& picked, positions& out)
{
    if (picked.size() == r) {
        out.push_back(picked);
        return;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (!used[i]) {
            used[i] = true;
            picked.push_back(i);
            ref_permutations(n, r, used, picked, out);
            picked.pop_back();
            used[i] = false;
        }
    }
}

positions combinations_of(std::size_t n, std::size_t r)
{
    positions out;
    std::vector<std::size_t> picked;
    ref_combinations(n, r, 0, picked, out);
    return out;
}

positions permutations_of(std::size_t n, std::size_t r)
{
    positions out;
    std::vector<std::size_t> picked;
    std::vector<bool> used(n);
    ref_permutations(n, r, used, picked, out);
    return out;
}

template<class Range, class T>
std::vector<std::vector<T>> by_positions(const positions& ps, const Range& values)
{
    std::vector<std::vector<T>> out;
    for (const auto& p : ps) {
        std::vector<T> one;
        for (std::size_t i : p) {
            one.push_back(values[static_cast<std::ranges::range_difference_t<Range>>(i)]);
        }
        out.push_back(std::move(one));
    }
    return out;
}

template<class V, class T>
std::vector<std::vector<T>> collected(V&& view)
{
    return std::forward<V>(view) | std::ranges::to<std::vector<std::vector<T>>>();
}

void every_small_input_against_the_reference()
{
    for (std::size_t n = 0; n <= 6; ++n) {
        std::vector<int> values(n);
        std::iota(values.begin(), values.end(), 10);
        for (std::size_t r = 0; r <= n + 2; ++r) {
            const auto signed_r = static_cast<std::ptrdiff_t>(r);
            CHECK((collected<decltype(morfo::combinations(values, signed_r)), int>(morfo::combinations(values, signed_r))
                   == by_positions<std::vector<int>, int>(combinations_of(n, r), values)));
            CHECK((collected<decltype(morfo::permutations(values, signed_r)), int>(morfo::permutations(values, signed_r))
                   == by_positions<std::vector<int>, int>(permutations_of(n, r), values)));
        }
        CHECK((collected<decltype(morfo::permutations(values)), int>(morfo::permutations(values))
               == by_positions<std::vector<int>, int>(permutations_of(n, n), values)));
    }
}

template<class R>
concept combines = requires(R&& r) { morfo::combinations(std::forward<R>(r), 1); };
template<class R>
concept permutes = requires(R&& r) { morfo::permutations(std::forward<R>(r), 1); };
template<class R>
concept permutes_all = requires(R&& r) { morfo::permutations(std::forward<R>(r)); };

static_assert(combines<std::vector<int>&>);
static_assert(combines<const std::vector<int>&>);
static_assert(combines<std::vector<int>>);
static_assert(combines<std::deque<int>&>);
static_assert(combines<std::array<int, 2>&>);
static_assert(combines<std::string&>);
static_assert(combines<std::string_view>);
static_assert(combines<std::span<int>>);
static_assert(combines<int (&)[2]>);
static_assert(combines<std::ranges::iota_view<int, int>>);
static_assert(!combines<std::list<int>&>);
static_assert(!combines<std::forward_list<int>&>);
static_assert(!combines<std::set<int>&>);
static_assert(!combines<support::one_pass<int>>);
static_assert(permutes<std::vector<int>&>);
static_assert(!permutes<std::list<int>&>);
static_assert(!permutes<std::set<int>&>);
static_assert(permutes_all<std::vector<int>&>);
static_assert(!permutes_all<std::list<int>&>);

template<class V>
void is_a_single_pass_view()
{
    static_assert(std::ranges::input_range<V>);
    static_assert(std::ranges::view<V>);
    static_assert(!std::ranges::forward_range<V>);
    static_assert(!std::ranges::sized_range<V>);
}

template<class V, class T>
void yields_fresh_vectors()
{
    static_assert(std::same_as<std::ranges::range_value_t<V>, std::vector<T>>);
    static_assert(std::same_as<std::ranges::range_reference_t<V>, std::vector<T>>);
}

void view_properties()
{
    using as_lvalue = decltype(morfo::combinations(std::declval<std::vector<int>&>(), 1));
    using as_rvalue = decltype(morfo::combinations(std::declval<std::vector<int>>(), 1));
    using p_lvalue = decltype(morfo::permutations(std::declval<std::vector<int>&>(), 1));
    using p_rvalue = decltype(morfo::permutations(std::declval<std::vector<int>>()));
    is_a_single_pass_view<as_lvalue>();
    is_a_single_pass_view<as_rvalue>();
    is_a_single_pass_view<p_lvalue>();
    is_a_single_pass_view<p_rvalue>();
    yields_fresh_vectors<as_lvalue, int>();
    yields_fresh_vectors<p_rvalue, int>();
    yields_fresh_vectors<decltype(morfo::combinations(std::declval<std::string&>(), 1)), char>();
}

template<class T>
void every_element_type()
{
    const std::vector<T> values{T{1}, T{2}, T{3}};
    const std::vector<std::vector<T>> c{{T{1}, T{2}}, {T{1}, T{3}}, {T{2}, T{3}}};
    CHECK((morfo::combinations(values, 2) | std::ranges::to<std::vector>()) == c);
    CHECK((morfo::permutations(values, 3) | std::ranges::to<std::vector>()).size() == 6);
}

void every_input_shape()
{
    const std::vector<std::vector<int>> pairs{{1, 2}, {1, 3}, {2, 3}};
    const std::array<int, 3> a{1, 2, 3};
    std::deque<int> d{1, 2, 3};
    int raw[]{1, 2, 3};
    std::span<int> s{raw};
    CHECK((morfo::combinations(a, 2) | std::ranges::to<std::vector>()) == pairs);
    CHECK((morfo::combinations(d, 2) | std::ranges::to<std::vector>()) == pairs);
    CHECK((morfo::combinations(raw, 2) | std::ranges::to<std::vector>()) == pairs);
    CHECK((morfo::combinations(s, 2) | std::ranges::to<std::vector>()) == pairs);
    CHECK((morfo::combinations(std::views::iota(1, 4), 2) | std::ranges::to<std::vector>()) == pairs);
    CHECK((morfo::combinations(std::vector<int>{1, 2, 3} | std::views::all, 2) | std::ranges::to<std::vector>()) == pairs);
    CHECK(((morfo::combinations(std::views::iota(1LL, 4LL), 2) | std::ranges::to<std::vector>())
          == std::vector<std::vector<long long>>{{1, 2}, {1, 3}, {2, 3}}));
    const std::string text = "abc";
    CHECK(((morfo::combinations(text, 2) | std::ranges::to<std::vector>())
          == std::vector<std::vector<char>>{{'a', 'b'}, {'a', 'c'}, {'b', 'c'}}));
    CHECK(((morfo::combinations(std::string_view{"ab"}, 1) | std::ranges::to<std::vector>())
          == std::vector<std::vector<char>>{{'a'}, {'b'}}));

    const std::vector<std::string> words{"x", "y"};
    CHECK(((morfo::permutations(words) | std::ranges::to<std::vector>())
          == std::vector<std::vector<std::string>>{{"x", "y"}, {"y", "x"}}));

    const std::vector<bool> flags{true, false};
    CHECK(((morfo::permutations(flags, 1) | std::ranges::to<std::vector>())
          == std::vector<std::vector<bool>>{{true}, {false}}));

    const std::vector<int> base{1, 2, 3};
    auto doubled = base | std::views::transform([](int x) { return x * 2; });
    CHECK(((morfo::combinations(doubled, 1) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{2}, {4}, {6}}));
    CHECK(((morfo::combinations(base | std::views::reverse, 1) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{3}, {2}, {1}}));
    CHECK((morfo::permutations(std::array<int, 2>{1, 2}) | std::ranges::to<std::vector>()).size() == 2);
}

void r_edges()
{
    const std::vector<int> three{1, 2, 3};
    const std::vector<int> none;

    const auto one_empty = std::vector<std::vector<int>>{{}};
    CHECK((morfo::combinations(three, 0) | std::ranges::to<std::vector>()) == one_empty);
    CHECK((morfo::permutations(three, 0) | std::ranges::to<std::vector>()) == one_empty);
    CHECK((morfo::combinations(none, 0) | std::ranges::to<std::vector>()) == one_empty);
    CHECK((morfo::permutations(none, 0) | std::ranges::to<std::vector>()) == one_empty);
    CHECK((morfo::permutations(none) | std::ranges::to<std::vector>()) == one_empty);

    auto c4 = morfo::combinations(three, 4);
    CHECK(c4.begin() == std::default_sentinel);
    CHECK((morfo::combinations(none, 1) | std::ranges::to<std::vector>()).empty());
    CHECK((morfo::permutations(three, 4) | std::ranges::to<std::vector>()).empty());
    CHECK((morfo::permutations(none, 1) | std::ranges::to<std::vector>()).empty());

    // Raised at the call, not at the first step of the view.
    const auto invalid_at_call = [&](auto make) {
        try {
            (void)make();
        } catch (const std::invalid_argument& e) {
            return std::string{e.what()};
        }
        return std::string{};
    };
    CHECK(invalid_at_call([&] { return morfo::combinations(three, -1); }).contains("-1"));
    CHECK(invalid_at_call([&] { return morfo::permutations(three, -1); }).contains("-1"));
    CHECK(!invalid_at_call([&] { return morfo::combinations(three, std::numeric_limits<std::ptrdiff_t>::min()); }).empty());
    CHECK(!invalid_at_call([&] { return morfo::permutations(none, -5); }).empty());

    // r far past the input is an empty sequence, even at the type's maximum.
    auto huge_r = morfo::combinations(three, std::numeric_limits<std::ptrdiff_t>::max());
    CHECK(huge_r.begin() == std::default_sentinel);
    auto huge_p = morfo::permutations(three, std::numeric_limits<std::ptrdiff_t>::max());
    CHECK(huge_p.begin() == std::default_sentinel);
}

void duplicates_kept_and_input_order()
{
    const std::vector<int> repeated{2, 1, 2};
    CHECK(((morfo::combinations(repeated, 2) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{2, 1}, {2, 2}, {1, 2}}));
    CHECK(((morfo::permutations(repeated, 2) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{2, 1}, {2, 2}, {1, 2}, {1, 2}, {2, 2}, {2, 1}}));
    // Not sorted first: the output starts from the input's own order.
    const std::vector<int> descending{3, 2, 1};
    CHECK(((morfo::combinations(descending, 2) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{3, 2}, {3, 1}, {2, 1}}));
    CHECK(descending == std::vector<int>({3, 2, 1}));
    CHECK(repeated == std::vector<int>({2, 1, 2}));
}

void single_pass_begin_rewinds()
{
    const std::vector<int> values{1, 2, 3};
    auto c = morfo::combinations(values, 1);
    auto first = c.begin();
    CHECK((*first == std::vector<int>{1}));
    ++first;
    CHECK((*first == std::vector<int>{2}));
    // begin() winds the one cursor back to the start.
    auto again = c.begin();
    CHECK((*again == std::vector<int>{1}));

    auto p = morfo::permutations(values, 1);
    (void)std::ranges::next(p.begin(), std::default_sentinel);
    auto p_again = p.begin();
    CHECK((*p_again == std::vector<int>{1}));

    // Post-increment works, and dereferencing twice does not advance.
    auto it = c.begin();
    it++;
    CHECK((*it == std::vector<int>{2}));
    CHECK((*it == std::vector<int>{2}));
}

void an_rvalue_input_is_owned()
{
    // The temporary dies at the end of the full expression; the view keeps its own.
    auto owned = morfo::combinations(std::vector<int>{7, 8, 9}, 2);
    CHECK(((owned | std::ranges::to<std::vector>()) == std::vector<std::vector<int>>{{7, 8}, {7, 9}, {8, 9}}));

    auto owned_perm = morfo::permutations(std::vector<int>{7, 8});
    CHECK(((owned_perm | std::ranges::to<std::vector>()) == std::vector<std::vector<int>>{{7, 8}, {8, 7}}));

    // An lvalue is borrowed, so a later write shows through.
    std::vector<int> shared{1, 2};
    auto borrowed = morfo::combinations(shared, 1);
    shared[0] = 5;
    CHECK(*borrowed.begin() == std::vector<int>{5});
}

void composes_with_views()
{
    const std::vector<int> values{1, 2, 3, 4};
    const auto sums = morfo::combinations(values, 2)
        | std::views::transform([](const std::vector<int>& pair) { return pair[0] + pair[1]; })
        | std::ranges::to<std::vector>();
    CHECK(sums == std::vector<int>({3, 4, 5, 5, 6, 7}));
    const auto first_two = morfo::permutations(values, 2) | std::views::take(2) | std::ranges::to<std::vector>();
    CHECK(first_two == std::vector<std::vector<int>>({{1, 2}, {1, 3}}));
}

} // namespace

int main()
{
    every_small_input_against_the_reference();
    view_properties();
    for_each_type<signed char, short, int, unsigned, long long, double, float, char>([]<class T>() { every_element_type<T>(); });
    every_input_shape();
    r_edges();
    duplicates_kept_and_input_order();
    single_pass_begin_rewinds();
    an_rvalue_input_is_owned();
    composes_with_views();
    return morfo_test::report();
}
