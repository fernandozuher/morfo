// The collections templates over the shapes the shared table cannot reach:
// range categories, element types, explicit Map arguments, single-pass input,
// the kind of each failure, and what the concepts turn away.
import std;
import morfo;

#include "test_support.hpp"

using support::equal;
using support::for_each_type;
using support::once;

namespace {

template<class R>
concept can_at = requires(R&& r) { morfo::at(std::forward<R>(r), 0); };
template<class C>
concept can_unique = requires(C& c) { morfo::unique(c); };
template<class A, class B, class T>
concept can_zip = requires(A&& a, B&& b, T fill) { morfo::zip_longest(std::forward<A>(a), std::forward<B>(b), fill); };
template<class R>
concept can_distinct = requires(R&& r) { morfo::distinct(std::forward<R>(r)); };

struct not_hashable {
    int value;
    bool operator==(const not_hashable&) const = default;
};
static_assert(!can_distinct<std::vector<not_hashable>&>);
static_assert(can_distinct<std::vector<std::string>&>);
static_assert(can_distinct<support::one_pass<int>>);

static_assert(can_at<std::vector<int>&>);
static_assert(can_at<const std::vector<int>&>);
static_assert(can_at<std::deque<int>&>);
static_assert(can_at<std::array<int, 2>&>);
static_assert(can_at<std::string&>);
static_assert(can_at<std::string_view&>);
static_assert(can_at<std::span<int>&>);
static_assert(can_at<int (&)[3]>);
static_assert(can_at<std::ranges::iota_view<int, int>>);
static_assert(!can_at<std::list<int>&>);
static_assert(!can_at<std::forward_list<int>&>);
static_assert(!can_at<std::set<int>&>);
static_assert(!can_at<std::unordered_set<int>&>);
static_assert(!can_at<support::one_pass<int>>);

static_assert(can_unique<std::vector<int>>);
static_assert(can_unique<std::list<int>>);
static_assert(can_unique<std::deque<int>>);
static_assert(can_unique<std::string>);
static_assert(!can_unique<const std::vector<int>>);
static_assert(!can_unique<std::forward_list<int>>);
static_assert(!can_unique<std::set<int>>);
static_assert(!can_unique<std::array<int, 3>>);
static_assert(!can_unique<std::span<int>>);

static_assert(can_zip<std::vector<int>&, std::vector<long>&, int>);
static_assert(can_zip<std::list<int>&, support::one_pass<int>, int>);
static_assert(!can_zip<std::vector<int>&, std::vector<std::string>&, int>);
static_assert(!can_zip<std::vector<std::unique_ptr<int>>&, std::vector<std::unique_ptr<int>>&, std::unique_ptr<int>>);

// The index parameter is the range's own signed difference type.
template<class R>
using at_index_t = decltype(morfo::at(std::declval<R>(), std::declval<std::ranges::range_difference_t<R>>()));
static_assert(std::same_as<at_index_t<std::vector<int>&>, int&>);
static_assert(std::signed_integral<std::ranges::range_difference_t<std::vector<int>&>>);

template<class T>
void at_shapes()
{
    std::vector<T> values{T{1}, T{2}, T{3}};
    static_assert(std::same_as<decltype(morfo::at(values, 0)), T&>);
    static_assert(std::same_as<decltype(morfo::at(std::as_const(values), 0)), const T&>);

    CHECK(morfo::at(values, 0) == T{1});
    CHECK(morfo::at(values, 2) == T{3});
    CHECK(morfo::at(values, -1) == T{3});
    CHECK(morfo::at(values, -3) == T{1});

    morfo::at(values, -1) = T{9};
    CHECK(values.back() == T{9});
    morfo::at(values, 0) = T{7};
    CHECK(values.front() == T{7});
    CHECK(&morfo::at(values, 1) == &values[1]);
}

void at_every_shape()
{
    std::deque<int> d{1, 2, 3};
    CHECK(morfo::at(d, -1) == 3);
    morfo::at(d, 0) = 5;
    CHECK(d.front() == 5);

    std::array<int, 3> a{1, 2, 3};
    morfo::at(a, -2) = 6;
    CHECK(a[1] == 6);

    int raw[]{1, 2, 3};
    morfo::at(raw, -3) = 8;
    CHECK(raw[0] == 8);
    static_assert(std::same_as<decltype(morfo::at(raw, 0)), int&>);

    std::span<int> s{raw};
    morfo::at(s, 1) = 11;
    CHECK(raw[1] == 11);

    std::string text = "abc";
    morfo::at(text, -1) = 'z';
    CHECK(text == "abz");
    static_assert(std::same_as<decltype(morfo::at(text, 0)), char&>);

    const std::string_view view = "xyz";
    CHECK(morfo::at(view, -1) == 'z');
    static_assert(std::same_as<decltype(morfo::at(view, 0)), const char&>);

    CHECK(morfo::at(std::views::iota(10, 13), -1) == 12);
    static_assert(std::same_as<decltype(morfo::at(std::views::iota(10, 13), 0)), int>);
    CHECK(morfo::at(std::views::iota(10LL, 13LL), -1) == 12LL);

    const std::vector<int> base{1, 2, 3};
    CHECK(morfo::at(base | std::views::transform([](int x) { return x * 2; }), -1) == 6);
    CHECK(morfo::at(base | std::views::reverse, 0) == 3);

    std::vector<bool> flags{false, true};
    morfo::at(flags, 0) = true;
    CHECK(flags[0]);
    CHECK(morfo::at(flags, -1));
}

void at_out_of_range()
{
    const std::vector<int> three{1, 2, 3};
    const std::vector<int> none;
    const auto throws_range = [](auto&& range, std::ptrdiff_t index) {
        try {
            (void)morfo::at(range, index);
        } catch (const std::out_of_range& e) {
            return std::string{e.what()};
        }
        return std::string{};
    };

    CHECK(!throws_range(three, 3).empty());
    CHECK(!throws_range(three, -4).empty());
    CHECK(!throws_range(none, 0).empty());
    CHECK(!throws_range(none, -1).empty());
    CHECK(!throws_range(three, std::numeric_limits<std::ptrdiff_t>::max()).empty());
    CHECK(!throws_range(three, std::numeric_limits<std::ptrdiff_t>::min()).empty());
    CHECK(!throws_range(three, std::numeric_limits<std::ptrdiff_t>::min() + 3).empty());

    // The message names the index the caller asked for, not the resolved one.
    CHECK(throws_range(none, -1).contains("-1"));
    CHECK(throws_range(three, -4).contains("-4"));
    CHECK(throws_range(three, 3).contains("3"));

    CHECK(throws_range(std::string{"ab"}, 2).size() > 0);
    std::array<int, 0> zero{};
    CHECK(!throws_range(zero, 0).empty());
    CHECK(!throws_range(std::views::iota(0, 0), 0).empty());
}

template<class T>
void counter_arm(std::initializer_list<T> values, const T& repeated, std::size_t times)
{
    const std::vector<T> input(values);
    const auto default_map = morfo::counter(input);
    static_assert(std::same_as<std::remove_const_t<decltype(default_map)>, std::unordered_map<T, std::size_t>>);
    CHECK(default_map.at(repeated) == times);

    const auto sorted = morfo::counter<std::map<T, int>>(input);
    static_assert(std::same_as<std::remove_const_t<decltype(sorted)>, std::map<T, int>>);
    CHECK(sorted.at(repeated) == static_cast<int>(times));
    CHECK(default_map.size() == sorted.size());
    CHECK(input == std::vector<T>(values));
}

void counter_arms()
{
    counter_arm<int>({1, 2, 1, 1}, 1, 3);
    counter_arm<long long>({1LL << 40, 2, 1LL << 40}, 1LL << 40, 2);
    counter_arm<char>({'a', 'b', 'a'}, 'a', 2);
    counter_arm<std::string>({"x", "y", "x"}, "x", 2);
    counter_arm<double>({1.5, 2.5, 1.5}, 1.5, 2);

    CHECK(morfo::counter(std::vector<int>{}).empty());
    CHECK((morfo::counter<std::map<int, int>>(std::vector<int>{}).empty()));

    CHECK(morfo::counter(std::list<int>{1, 1, 2}).at(1) == 2);
    CHECK(morfo::counter(std::deque<int>{1, 1, 2}).at(2) == 1);
    CHECK(morfo::counter(std::set<int>{1, 1, 2}).at(1) == 1);
    CHECK(morfo::counter(std::multiset<int>{1, 1, 2}).at(1) == 2);
    CHECK(morfo::counter(std::string{"hello"}).at('l') == 2);
    CHECK(morfo::counter(std::string_view{"hello"}).at('h') == 1);
    const int raw[]{7, 7, 8};
    CHECK(morfo::counter(raw).at(7) == 2);
    CHECK(morfo::counter(std::span<const int>{raw}).at(8) == 1);
    CHECK(morfo::counter(std::views::iota(0, 4) | std::views::transform([](int x) { return x % 2; })).at(1) == 2);

    auto single = once<int>({1, 2, 1});
    const auto counted = morfo::counter(single);
    CHECK(counted.at(1) == 2);
    CHECK(single.position() == 3);
    CHECK(single.begins() == 1);

    // The Map decides the counter's type and order; any Map with operator[] that counts.
    const auto as_long = morfo::counter<std::map<int, long>>(std::vector<int>{3, 1, 3});
    CHECK(as_long.begin()->first == 1);
    CHECK(as_long.at(3) == 2L);
    const auto hashed = morfo::counter<std::unordered_map<std::string, unsigned>>(std::vector<std::string>{"a", "a"});
    CHECK(hashed.at("a") == 2U);
    const auto flat = morfo::counter<std::flat_map<int, int>>(std::vector<int>{2, 2});
    CHECK(flat.at(2) == 2);

    const std::vector<bool> flags{true, false, true};
    CHECK(morfo::counter(flags).at(true) == 2);
    CHECK((morfo::counter<std::map<bool, int>>(flags).at(false) == 1));

    // A NaN is a key unequal to itself, so each one counts as its own.
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(morfo::counter(std::vector<double>{nan, nan}).size() == 2);
    // 0.0 and -0.0 are equal, so they are one key.
    CHECK(morfo::counter(std::vector<double>{0.0, -0.0}).at(0.0) == 2);
}

struct person {
    int id;
    std::string name;
    int age() const { return id * 10; }
};

void group_by_key_kinds()
{
    const std::vector<int> values{1, 2, 3, 4, 5};

    const auto by_lambda = morfo::group_by(values, [](int x) { return x % 2; });
    static_assert(std::same_as<std::remove_const_t<decltype(by_lambda)>, std::unordered_map<int, std::vector<int>>>);
    CHECK((by_lambda.at(1) == std::vector<int>{1, 3, 5}));
    CHECK((by_lambda.at(0) == std::vector<int>{2, 4}));

    const auto by_map = morfo::group_by<std::map<int, std::vector<int>>>(values, [](int x) { return -x % 2; });
    static_assert(std::same_as<std::remove_const_t<decltype(by_map)>, std::map<int, std::vector<int>>>);
    CHECK(by_map.begin()->first == -1);

    int (*function_key)(int) = [](int x) { return x % 2; };
    CHECK(morfo::group_by(values, function_key).at(1).size() == 3);

    auto mutable_key = [n = 0](int) mutable { return n++ % 2; };
    CHECK(morfo::group_by(values, mutable_key).at(0).size() == 3);

    const std::vector<person> people{{1, "a"}, {2, "b"}, {1, "c"}};
    const auto by_data_member = morfo::group_by(people, &person::id);
    CHECK(by_data_member.at(1).size() == 2);
    CHECK(by_data_member.at(1)[1].name == "c");
    const auto by_member_function = morfo::group_by(people, &person::age);
    CHECK(by_member_function.at(20).size() == 1);

    const std::vector<std::string> words{"aa", "b", "cc"};
    const auto by_size = morfo::group_by(words, &std::string::size);
    CHECK((by_size.at(2) == std::vector<std::string>{"aa", "cc"}));

    const auto by_first = morfo::group_by(words, [](const std::string& s) { return s.front(); });
    static_assert(std::same_as<typename std::remove_const_t<decltype(by_first)>::key_type, char>);
    CHECK(by_first.at('b').size() == 1);

    // The result of the key is decayed for the map, so a key returning a reference still keys by value.
    const auto by_ref = morfo::group_by(words, [](const std::string& s) -> const std::string& { return s; });
    static_assert(std::same_as<typename std::remove_const_t<decltype(by_ref)>::key_type, std::string>);
    CHECK(by_ref.at("aa").size() == 1);
}

void group_by_shapes()
{
    CHECK(morfo::group_by(std::vector<int>{}, [](int x) { return x; }).empty());
    CHECK((morfo::group_by<std::map<int, std::vector<int>>>(std::vector<int>{}, [](int x) { return x; }).empty()));

    CHECK(morfo::group_by(std::list<int>{1, 2, 3}, [](int x) { return x % 2; }).at(1).size() == 2);
    CHECK(morfo::group_by(std::deque<int>{1, 2, 3}, [](int x) { return x % 2; }).at(0).size() == 1);
    CHECK(morfo::group_by(std::set<int>{1, 2, 3}, [](int x) { return x % 2; }).at(1).size() == 2);
    CHECK(morfo::group_by(std::string{"aba"}, [](char c) { return c; }).at('a') == std::vector<char>({'a', 'a'}));
    CHECK(morfo::group_by(std::views::iota(0, 4), [](int x) { return x % 2; }).at(1).size() == 2);

    auto single = once<int>({1, 2, 3});
    const auto grouped = morfo::group_by(single, [](int x) { return x % 2; });
    CHECK(grouped.at(1).size() == 2);
    CHECK(single.position() == 3);
    CHECK(single.begins() == 1);

    const std::map<int, std::deque<int>> into_deques
        = morfo::group_by<std::map<int, std::deque<int>>>(std::vector<int>{1, 2, 3}, [](int x) { return x % 2; });
    CHECK(into_deques.at(1).size() == 2);
    const std::map<int, std::list<int>> into_lists
        = morfo::group_by<std::map<int, std::list<int>>>(std::vector<int>{1, 2, 3}, [](int x) { return x % 2; });
    CHECK(into_lists.at(1).back() == 3);
    const auto hashed = morfo::group_by<std::unordered_map<int, std::vector<int>>>(
        std::vector<int>{1, 2, 3}, [](int x) { return x % 2; });
    CHECK(hashed.at(1).size() == 2);

    const std::vector<int> input{3, 1, 2};
    (void)morfo::group_by(input, [](int x) { return x; });
    CHECK((input == std::vector<int>{3, 1, 2}));
}

template<class T>
void distinct_arm(std::initializer_list<T> given, std::initializer_list<T> expected)
{
    const std::vector<T> input(given);
    const auto out = morfo::distinct(input);
    static_assert(std::same_as<std::remove_const_t<decltype(out)>, std::vector<T>>);
    CHECK(out == std::vector<T>(expected));
    CHECK(input == std::vector<T>(given));
}

void distinct_shapes()
{
    distinct_arm<int>({1, 2, 1, 1, 3}, {1, 2, 3});
    distinct_arm<long long>({5, 5, 4}, {5, 4});
    distinct_arm<char>({'b', 'a', 'b'}, {'b', 'a'});
    distinct_arm<std::string>({"x", "y", "x"}, {"x", "y"});
    distinct_arm<double>({1.5, 1.5, 0.5}, {1.5, 0.5});

    CHECK(equal(morfo::distinct(std::list<int>{2, 1, 2}), std::vector<int>{2, 1}));
    CHECK(equal(morfo::distinct(std::deque<int>{2, 1, 2}), std::vector<int>{2, 1}));
    CHECK(equal(morfo::distinct(std::set<int>{2, 1}), std::vector<int>{1, 2}));
    CHECK(equal(morfo::distinct(std::string{"aab"}), std::vector<char>{'a', 'b'}));
    CHECK(equal(morfo::distinct(std::views::iota(0, 6) | std::views::transform([](int x) { return x % 2; })),
                std::vector<int>{0, 1}));
    const int raw[]{1, 1, 2};
    CHECK(equal(morfo::distinct(raw), std::vector<int>{1, 2}));
    CHECK(morfo::distinct(std::vector<int>{}).empty());

    auto single = once<int>({2, 2, 3});
    CHECK(equal(morfo::distinct(single), std::vector<int>{2, 3}));
    CHECK(single.position() == 3);
    CHECK(single.begins() == 1);

    const std::vector<bool> flags{true, false, true};
    CHECK(equal(morfo::distinct(flags), std::vector<bool>{true, false}));

    // Sameness is the element's own ==: every NaN stays, and -0.0 folds into 0.0, the first one kept.
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(morfo::distinct(std::vector<double>{nan, nan, 1.0}).size() == 3);
    const auto zeros = morfo::distinct(std::vector<double>{-0.0, 0.0});
    CHECK(zeros.size() == 1);
    CHECK(std::signbit(zeros[0]));
}

void reduce_many_arities()
{
    const std::vector<int> v{1, 2, 3};
    auto zero = morfo::reduce_many(v);
    static_assert(std::same_as<decltype(zero), std::tuple<>>);

    CHECK(morfo::reduce_many(v, std::plus<>{}, 0) == std::tuple{6});
    CHECK((morfo::reduce_many(v, std::plus<>{}, 0, std::multiplies<>{}, 1) == std::tuple{6, 6}));
    const auto three = morfo::reduce_many(v, std::plus<>{}, 0, std::multiplies<>{}, 1, std::ranges::max, 0);
    CHECK((three == std::tuple{6, 6, 3}));
    const auto eight = morfo::reduce_many(v, std::plus<>{}, 0, std::plus<>{}, 1, std::plus<>{}, 2, std::plus<>{}, 3,
                                          std::plus<>{}, 4, std::plus<>{}, 5, std::plus<>{}, 6, std::plus<>{}, 7);
    CHECK((eight == std::tuple{6, 7, 8, 9, 10, 11, 12, 13}));
    // Arity is unbounded in C++, past the 2 to 8 other ports cap at.
    const auto twelve = morfo::reduce_many(v, std::plus<>{}, 0, std::plus<>{}, 1, std::plus<>{}, 2, std::plus<>{}, 3,
                                           std::plus<>{}, 4, std::plus<>{}, 5, std::plus<>{}, 6, std::plus<>{}, 7,
                                           std::plus<>{}, 8, std::plus<>{}, 9, std::plus<>{}, 10, std::plus<>{}, 11);
    CHECK(std::get<11>(twelve) == 17);
}

void reduce_many_accumulators()
{
    const std::vector<int> v{1, 2, 3};
    const auto mixed = morfo::reduce_many(
        v,
        std::plus<>{}, 0L,
        [](std::string acc, int x) { return acc + std::to_string(x); }, std::string{},
        [](std::vector<int> acc, int x) {
            acc.push_back(x * x);
            return acc;
        },
        std::vector<int>{},
        [](double acc, int x) { return acc + 0.5 * x; }, 0.0);
    static_assert(std::same_as<std::tuple_element_t<0, std::remove_const_t<decltype(mixed)>>, long>);
    static_assert(std::same_as<std::tuple_element_t<1, std::remove_const_t<decltype(mixed)>>, std::string>);
    static_assert(std::same_as<std::tuple_element_t<2, std::remove_const_t<decltype(mixed)>>, std::vector<int>>);
    static_assert(std::same_as<std::tuple_element_t<3, std::remove_const_t<decltype(mixed)>>, double>);
    CHECK(std::get<0>(mixed) == 6L);
    CHECK(std::get<1>(mixed) == "123");
    CHECK((std::get<2>(mixed) == std::vector<int>{1, 4, 9}));
    CHECK(std::get<3>(mixed) == 3.0);

    auto [sum, biggest, joined] = morfo::reduce_many(
        std::vector<int>{4, 9, 2},
        std::plus<>{}, 0,
        std::ranges::max, 0,
        [](std::string acc, int x) { return acc + std::to_string(x); }, std::string{});
    CHECK(sum == 15);
    CHECK(biggest == 9);
    CHECK(joined == "492");

    CHECK((morfo::reduce_many(std::vector<int>{4, 9, 2}, std::ranges::min, 100) == std::tuple{2}));
}

void reduce_many_inputs_and_order()
{
    CHECK(morfo::reduce_many(std::list<int>{1, 2}, std::plus<>{}, 0) == std::tuple{3});
    CHECK(morfo::reduce_many(std::set<int>{1, 2}, std::plus<>{}, 0) == std::tuple{3});
    CHECK(morfo::reduce_many(std::views::iota(1, 4), std::plus<>{}, 0) == std::tuple{6});
    CHECK(morfo::reduce_many(std::string{"ab"}, [](int n, char) { return n + 1; }, 0) == std::tuple{2});

    auto single = once<int>({1, 2, 3});
    CHECK((morfo::reduce_many(single, std::plus<>{}, 0, std::multiplies<>{}, 1) == std::tuple{6, 6}));
    CHECK(single.position() == 3);
    CHECK(single.begins() == 1);

    // Empty input gives the seeds back, and the operation is never called.
    bool called = false;
    const auto seeds = morfo::reduce_many(std::vector<int>{}, [&](int, int) { called = true; return 1; }, 42);
    CHECK(seeds == std::tuple{42});
    CHECK(!called);

    // Left fold, folds applied in argument order per element.
    std::vector<std::string> log;
    const auto step = [&log](std::string name) {
        return [&log, name](std::string acc, int x) {
            log.push_back(name + std::to_string(x));
            return acc + std::to_string(x);
        };
    };
    const auto ordered = morfo::reduce_many(std::vector<int>{1, 2}, step("a"), std::string{"s"}, step("b"), std::string{"t"});
    CHECK(std::get<0>(ordered) == "s12");
    CHECK(std::get<1>(ordered) == "t12");
    CHECK((log == std::vector<std::string>{"a1", "b1", "a2", "b2"}));

    // The mutable state of an operation lives through the whole fold.
    auto counting = [n = 0](int, int) mutable { return ++n; };
    CHECK(morfo::reduce_many(std::vector<int>{7, 7, 7}, counting, 0) == std::tuple{3});

    const std::vector<int> input{3, 2};
    (void)morfo::reduce_many(input, std::plus<>{}, 0);
    CHECK((input == std::vector<int>{3, 2}));
}

constexpr bool reduce_many_is_constexpr()
{
    const std::array<int, 3> a{1, 2, 3};
    return morfo::reduce_many(a, std::plus<>{}, 0, std::ranges::max, 0) == std::tuple{6, 3};
}
static_assert(reduce_many_is_constexpr());

template<class C>
void unique_arm(C c, C expected)
{
    auto& result = morfo::unique(c);
    CHECK(&result == &c);
    CHECK(c == expected);
}

void unique_arms()
{
    unique_arm<std::vector<int>>({1, 1, 2, 2, 1}, {1, 2, 1});
    unique_arm<std::vector<int>>({}, {});
    unique_arm<std::vector<int>>({5}, {5});
    unique_arm<std::vector<int>>({1, 1, 1}, {1});
    unique_arm<std::list<int>>({1, 1, 2, 1, 1}, {1, 2, 1});
    unique_arm<std::deque<int>>({3, 3, 4}, {3, 4});
    unique_arm<std::string>("aabbca", "abca");
    unique_arm<std::vector<std::string>>({"a", "a", "b"}, {"a", "b"});
    unique_arm<std::vector<double>>({0.0, -0.0, 1.0}, {0.0, 1.0});
    unique_arm<std::vector<bool>>({true, true, false, true}, {true, false, true});

    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::vector<double> nans{nan, nan};
    CHECK(morfo::unique(nans).size() == 2);

    std::vector<int> chained{2, 2, 3};
    CHECK(morfo::unique(morfo::unique(chained)).size() == 2);
    static_assert(std::same_as<decltype(morfo::unique(chained)), std::vector<int>&>);

    std::vector<int> sorted{3, 1, 3, 2, 1};
    std::ranges::sort(sorted);
    CHECK((morfo::unique(sorted) == std::vector<int>{1, 2, 3}));
}

void zip_longest_arms()
{
    using int_pair = std::pair<int, int>;
    const std::vector<int> a{1, 2, 3};
    const std::vector<int> b{4, 5};
    const auto left_longer = morfo::zip_longest(a, b, 0);
    static_assert(std::same_as<std::remove_const_t<decltype(left_longer)>, std::vector<int_pair>>);
    CHECK((left_longer == std::vector<int_pair>{{1, 4}, {2, 5}, {3, 0}}));
    CHECK((morfo::zip_longest(b, a, 9) == std::vector<int_pair>{{4, 1}, {5, 2}, {9, 3}}));
    CHECK((morfo::zip_longest(a, a, 0) == std::vector<int_pair>{{1, 1}, {2, 2}, {3, 3}}));
    CHECK((morfo::zip_longest(a, std::vector<int>{}, 7) == std::vector<int_pair>{{1, 7}, {2, 7}, {3, 7}}));
    CHECK((morfo::zip_longest(std::vector<int>{}, a, 7) == std::vector<int_pair>{{7, 1}, {7, 2}, {7, 3}}));
    CHECK(morfo::zip_longest(std::vector<int>{}, std::vector<int>{}, 7).empty());

    CHECK((morfo::zip_longest(std::list<int>{1, 2}, std::set<int>{3}, 0) == std::vector<int_pair>{{1, 3}, {2, 0}}));
    CHECK((morfo::zip_longest(std::deque<int>{1}, std::array<int, 2>{5, 6}, 0)
           == std::vector<int_pair>{{1, 5}, {0, 6}}));
    CHECK((morfo::zip_longest(std::views::iota(0, 2), std::views::iota(5, 6), -1)
           == std::vector<int_pair>{{0, 5}, {1, -1}}));

    auto single_a = once<int>({1, 2});
    auto single_b = once<int>({4});
    CHECK((morfo::zip_longest(single_a, single_b, 0) == std::vector<int_pair>{{1, 4}, {2, 0}}));
    CHECK(single_a.position() == 2);
    CHECK(single_b.position() == 1);
    CHECK(single_a.begins() == 1);
    CHECK(single_b.begins() == 1);

    // One T, the first range's: the second range and the fill convert to it.
    using long_pair = std::pair<long long, long long>;
    const std::vector<long long> wide{1LL << 40};
    const std::vector<int> narrow{1, 2};
    const auto converted = morfo::zip_longest(wide, narrow, 5);
    static_assert(std::same_as<std::remove_const_t<decltype(converted)>, std::vector<long_pair>>);
    CHECK((converted == std::vector<long_pair>{{1LL << 40, 1}, {5, 2}}));

    using string_pair = std::pair<std::string, std::string>;
    CHECK((morfo::zip_longest(std::vector<std::string>{"a"}, std::vector<const char*>{"b", "c"}, "z")
           == std::vector<string_pair>{{"a", "b"}, {"z", "c"}}));

    // The T can be named, and is then what both sides and the fill become.
    using dbl_pair = std::pair<double, double>;
    const auto named = morfo::zip_longest<const std::vector<int>&, const std::vector<int>&, double>(a, b, 0.5);
    CHECK((named == std::vector<dbl_pair>{{1.0, 4.0}, {2.0, 5.0}, {3.0, 0.5}}));

    CHECK((a == std::vector<int>{1, 2, 3}));
    CHECK((b == std::vector<int>{4, 5}));
}

} // namespace

int main()
{
    for_each_type<signed char, unsigned char, short, unsigned short, int, unsigned, long, unsigned long, long long,
                  unsigned long long, float, double>([]<class T>() { at_shapes<T>(); });
    at_every_shape();
    at_out_of_range();
    counter_arms();
    group_by_key_kinds();
    group_by_shapes();
    distinct_shapes();
    reduce_many_arities();
    reduce_many_accumulators();
    reduce_many_inputs_and_order();
    unique_arms();
    zip_longest_arms();
    return morfo_test::report();
}
