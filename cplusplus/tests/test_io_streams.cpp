// Every overload of read, readln and the skips through an std::istream&, the
// proxies and line_view; print and println through an std::ostream&; and the
// default arguments, by swapping std::cin's and std::cout's buffers. The
// fixtures of tests/run_io.py cover the bytes through a real process; what is
// here is the shape of each overload.
import std;
import morfo;

#include "test_support.hpp"

using support::for_each_type;
using support::once;

namespace {

template<class F>
bool throws_input_error(F f)
{
    try {
        (void)f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// What a failed read says, or why it is not the failure of the input it should be.
template<class F>
std::string message_of(F f)
{
    try {
        (void)f();
    } catch (const std::logic_error&) {
        return "(a logic_error: the input is not the caller's bug)";
    } catch (const std::runtime_error& e) {
        return e.what();
    }
    return "(nothing thrown)";
}

template<class T>
std::string reading(std::string text)
{
    std::istringstream is{std::move(text)};
    return message_of([&] { return morfo::read<T>(is); });
}

// Points std::cin at a string for a scope, and back.
class cin_from {
    std::istringstream source_;
    std::streambuf* old_;

public:
    explicit cin_from(std::string text) : source_(std::move(text)), old_(std::cin.rdbuf(source_.rdbuf()))
    {
        std::cin.clear();
    }
    ~cin_from()
    {
        std::cin.rdbuf(old_);
        std::cin.clear();
    }
};

class cout_captured {
    std::ostringstream sink_;
    std::streambuf* old_;

public:
    cout_captured() : old_(std::cout.rdbuf(sink_.rdbuf())) {}
    ~cout_captured() { std::cout.rdbuf(old_); }
    std::string text() const { return sink_.str(); }
};

struct point {
    int x = 0;
    int y = 0;
    bool operator==(const point&) const = default;
};

std::istream& operator>>(std::istream& is, point& p)
{
    return is >> p.x >> p.y;
}

std::ostream& operator<<(std::ostream& os, const point& p)
{
    return os << p.x << ':' << p.y;
}

struct cannot_stream {};

template<class R>
auto as_vector(R&& r)
{
    return std::forward<R>(r) | std::ranges::to<std::vector>();
}

using morfo::line_view;
using morfo::readable_range_container;
using morfo::stream_readable;
using morfo::stream_writable;

static_assert(stream_readable<int>);
static_assert(stream_readable<double>);
static_assert(stream_readable<std::string>);
static_assert(stream_readable<point>);
static_assert(!stream_readable<std::vector<int>>);
static_assert(!stream_readable<cannot_stream>);
static_assert(readable_range_container<std::vector<int>>);
static_assert(readable_range_container<std::list<double>>);
static_assert(readable_range_container<std::deque<std::string>>);
static_assert(readable_range_container<std::set<int>>);
static_assert(readable_range_container<std::multiset<int>>);
static_assert(readable_range_container<std::unordered_set<int>>);
static_assert(readable_range_container<std::vector<point>>);
static_assert(!readable_range_container<std::string>);
static_assert(!readable_range_container<std::map<int, int>>);
static_assert(!readable_range_container<std::vector<std::vector<int>>>);
static_assert(stream_writable<int>);
static_assert(stream_writable<std::string>);
static_assert(stream_writable<point>);
static_assert(!stream_writable<std::vector<int>>);
static_assert(!stream_writable<cannot_stream>);

template<class R>
concept printable = requires(R&& r, std::ostream& os) { morfo::print(std::forward<R>(r), " ", os); };
template<class R>
concept printable_ln = requires(R&& r, std::ostream& os) { morfo::println(std::forward<R>(r), os); };
static_assert(printable<std::vector<int>&>);
static_assert(printable<std::list<point>&>);
static_assert(!printable<std::vector<std::vector<int>>&>);
static_assert(!printable<std::vector<cannot_stream>&>);
static_assert(printable_ln<std::vector<std::string>&>);
static_assert(!printable_ln<std::vector<std::vector<int>>&>);

// The proxies are named by what the readers return: `detail` is the library's
// own and is not exported.
using read_proxy = decltype(morfo::read(std::declval<std::istream&>()));
using read_n_proxy = decltype(morfo::read(std::size_t{}, std::declval<std::istream&>()));
using readln_proxy = decltype(morfo::readln(std::declval<std::istream&>()));
static_assert(!std::same_as<read_proxy, read_n_proxy> && !std::same_as<read_proxy, readln_proxy>);

static_assert(std::convertible_to<read_n_proxy, std::vector<int>>);
static_assert(std::convertible_to<read_n_proxy, std::set<std::string>>);
static_assert(!std::convertible_to<read_n_proxy, std::map<int, int>>);
static_assert(!std::convertible_to<read_n_proxy, std::string>);
static_assert(std::convertible_to<readln_proxy, std::vector<int>>);
static_assert(!std::convertible_to<readln_proxy, std::map<int, int>>);
static_assert(std::convertible_to<read_proxy, int>);
static_assert(std::convertible_to<read_proxy, std::string>);
// A proxy that reads when it converts does so where it is made. Kept in a
// variable it would read another token at each conversion, so a named one
// does not convert, implicitly or by a cast.
static_assert(!std::convertible_to<read_proxy&, int>);
static_assert(!std::convertible_to<const read_proxy&, int>);
static_assert(!std::constructible_from<int, read_proxy&>);
static_assert(!std::convertible_to<read_n_proxy&, std::vector<int>>);
static_assert(!std::convertible_to<const read_n_proxy&, std::vector<int>>);
// The line proxy has read its line already, and converts as often as asked.
static_assert(std::convertible_to<const readln_proxy&, std::vector<int>>);

static_assert(std::ranges::input_range<line_view<int>>);
static_assert(std::ranges::view<line_view<int>>);
static_assert(!std::ranges::forward_range<line_view<int>>);
static_assert(std::same_as<std::ranges::range_value_t<line_view<std::string>>, std::string>);
static_assert(std::same_as<decltype(morfo::readln<int>(std::declval<std::istream&>())), line_view<int>>);
static_assert(std::same_as<decltype(morfo::readln<std::vector<int>>(std::declval<std::istream&>())), std::vector<int>>);
static_assert(std::same_as<decltype(morfo::readln<int, std::set>(std::declval<std::istream&>())), std::set<int>>);
static_assert(std::same_as<decltype(morfo::read<int>(std::declval<std::istream&>())), int>);
static_assert(std::same_as<decltype(morfo::read<std::vector<int>>(1, std::declval<std::istream&>())), std::vector<int>>);
static_assert(std::same_as<decltype(morfo::read<int, std::list>(1, std::declval<std::istream&>())), std::list<int>>);
static_assert(std::same_as<decltype(morfo::read<int, char, std::string>(std::declval<std::istream&>())),
                           std::tuple<int, char, std::string>>);
static_assert(std::same_as<decltype(morfo::read<std::vector<int>>(1)), std::vector<int>>);
static_assert(std::same_as<decltype(morfo::readln<int, std::vector>()), std::vector<int>>);

template<class T>
void scalar_arm(std::string_view low, T low_value, std::string_view high, T high_value)
{
    static_assert(std::same_as<decltype(morfo::read<T>(std::declval<std::istream&>())), T>);
    std::istringstream is{std::string{low} + " " + std::string{high}};
    CHECK(morfo::read<T>(is) == low_value);
    CHECK(morfo::read<T>(is) == high_value);
    CHECK(throws_input_error([&] { return morfo::read<T>(is); }));
}

template<class T>
void past_limits_rejected(std::string text)
{
    std::istringstream is{text};
    CHECK(throws_input_error([&] { return morfo::read<T>(is); }));
}

template<class T>
void not_a_number_rejected()
{
    for (std::string_view bad : {"x", "1x", "1.5", "+", "-", "--1", "0x"}) {
        std::istringstream is{std::string{bad}};
        CHECK(throws_input_error([&] { return morfo::read<T>(is); }));
    }
}

void scalars()
{
    scalar_arm<short>("-32768", -32768, "32767", 32767);
    scalar_arm<unsigned short>("0", 0, "65535", 65535);
    scalar_arm<int>("-2147483648", std::numeric_limits<int>::min(), "2147483647", 2147483647);
    scalar_arm<unsigned>("0", 0, "4294967295", 4294967295U);
    scalar_arm<long long>("-9223372036854775808", std::numeric_limits<long long>::min(), "9223372036854775807",
                          std::numeric_limits<long long>::max());
    scalar_arm<unsigned long long>("0", 0ULL, "18446744073709551615", std::numeric_limits<unsigned long long>::max());
    scalar_arm<long>("-5", -5L, "6", 6L);
    scalar_arm<unsigned long>("0", 0UL, "7", 7UL);
    scalar_arm<float>("-1.5", -1.5F, "2.5", 2.5F);
    scalar_arm<double>("-1.5", -1.5, "1e300", 1e300);
    scalar_arm<long double>("-1.5", -1.5L, "2.5", 2.5L);

    past_limits_rejected<short>("32768");
    past_limits_rejected<short>("-32769");
    past_limits_rejected<unsigned short>("65536");
    past_limits_rejected<int>("2147483648");
    past_limits_rejected<int>("-2147483649");
    past_limits_rejected<unsigned>("4294967296");
    past_limits_rejected<long long>("9223372036854775808");
    past_limits_rejected<unsigned long long>("18446744073709551616");
    past_limits_rejected<float>("1e39");
    past_limits_rejected<double>("1e400");

    for_each_type<short, unsigned short, int, unsigned, long, long long, unsigned long long>(
        []<class T>() { not_a_number_rejected<T>(); });

    std::istringstream floats{"1.5x"};
    CHECK(throws_input_error([&] { return morfo::read<double>(floats); }));
    std::istringstream floats2{"1.2.3"};
    CHECK(throws_input_error([&] { return morfo::read<double>(floats2); }));
}

void bools_and_chars()
{
    std::istringstream bits{"1 0 2"};
    CHECK(morfo::read<bool>(bits) == true);
    CHECK(morfo::read<bool>(bits) == false);
    CHECK(throws_input_error([&] { return morfo::read<bool>(bits); }));

    // The three character types take one character, not a token or a number.
    std::istringstream chars{"ab c"};
    CHECK(morfo::read<char>(chars) == 'a');
    CHECK(morfo::read<signed char>(chars) == static_cast<signed char>('b'));
    CHECK(morfo::read<unsigned char>(chars) == static_cast<unsigned char>('c'));
    CHECK(throws_input_error([&] { return morfo::read<char>(chars); }));

    std::istringstream digit{"5"};
    CHECK(morfo::read<signed char>(digit) == static_cast<signed char>('5'));

    std::istringstream word{"  héllo\tworld\n"};
    CHECK(morfo::read<std::string>(word) == "héllo");
    CHECK(morfo::read<std::string>(word) == "world");
    CHECK(throws_input_error([&] { return morfo::read<std::string>(word); }));

    std::istringstream user{"3 4 5"};
    CHECK((morfo::read<point>(user) == point{3, 4}));
    CHECK(throws_input_error([&] { return morfo::read<point>(user); }));
}

void the_scalar_proxy()
{
    std::istringstream is{"1 2.5 word 7"};
    const int a = morfo::read(is);
    const double b = morfo::read(is);
    const std::string c = morfo::read(is);
    CHECK(a == 1);
    CHECK(b == 2.5);
    CHECK(c == "word");
    // Nothing is read before the conversion, and a proxy kept in a variable
    // converts only when it is given up.
    auto proxy = morfo::read(is);
    static_assert(std::same_as<decltype(proxy), read_proxy>);
    CHECK(static_cast<int>(std::move(proxy)) == 7);
    CHECK(throws_input_error([&] { return static_cast<int>(morfo::read(is)); }));

    std::istringstream bad{"x"};
    auto not_yet = morfo::read(bad);
    CHECK(throws_input_error([&] { const int v = std::move(not_yet); return v; }));
}

template<class C>
void counted_container(std::string text, std::size_t n, C expected)
{
    {
        std::istringstream is{text};
        const C by_proxy = morfo::read(n, is);
        CHECK(by_proxy == expected);
    }
    {
        std::istringstream is{text};
        const C named = morfo::read<C>(n, is);
        CHECK(named == expected);
    }
}

void counted_reads()
{
    counted_container<std::vector<int>>("1 2 3 4", 3, {1, 2, 3});
    counted_container<std::deque<int>>("1 2 3", 2, {1, 2});
    counted_container<std::list<int>>("1 2", 2, {1, 2});
    counted_container<std::set<int>>("3 1 3", 3, {1, 3});
    counted_container<std::multiset<int>>("3 1 3", 3, {1, 3, 3});
    counted_container<std::unordered_set<int>>("3 1 3", 3, {1, 3});
    counted_container<std::vector<std::string>>("a b", 2, {"a", "b"});
    counted_container<std::vector<double>>("1.5 -2", 2, {1.5, -2.0});
    counted_container<std::vector<point>>("1 2 3 4", 2, {{1, 2}, {3, 4}});
    counted_container<std::vector<char>>("x y", 2, {'x', 'y'});

    std::istringstream empty_count{"7"};
    const std::vector<int> nothing = morfo::read(0, empty_count);
    CHECK(nothing.empty());
    CHECK(morfo::read<int>(empty_count) == 7);

    // Named element and container, separately.
    std::istringstream a{"1 2"};
    CHECK((morfo::read<int, std::vector>(2, a) == std::vector<int>{1, 2}));
    std::istringstream b{"2 1"};
    CHECK((morfo::read<int, std::set>(2, b) == std::set<int>{1, 2}));
    std::istringstream c{"a"};
    CHECK((morfo::read<std::string, std::list>(1, c) == std::list<std::string>{"a"}));
    std::istringstream d{"1.5"};
    CHECK((morfo::read<double, std::deque>(1, d) == std::deque<double>{1.5}));
    std::istringstream e{"1 1"};
    CHECK((morfo::read<int, std::multiset>(2, e) == std::multiset<int>{1, 1}));

    std::istringstream short_input{"1"};
    CHECK(throws_input_error([&] { return morfo::read<std::vector<int>>(2, short_input); }));
    std::istringstream short_named{"1"};
    CHECK(throws_input_error([&] { return morfo::read<int, std::vector>(2, short_named); }));
    std::istringstream short_proxy{"1"};
    auto proxy = morfo::read(2, short_proxy);
    CHECK(throws_input_error([&] { const std::vector<int> v = std::move(proxy); return v; }));
    std::istringstream bad_token{"1 x"};
    CHECK(throws_input_error([&] { return morfo::read<std::vector<int>>(2, bad_token); }));
}

void the_lazy_count()
{
    std::istringstream is{"1 2 3 tail"};
    auto lazy = morfo::read<int>(2, is);
    static_assert(std::ranges::input_range<decltype(lazy)>);
    static_assert(std::ranges::sized_range<decltype(lazy)>);
    CHECK(is.tellg() == std::streampos{0});
    CHECK(std::ranges::size(lazy) == 2);
    CHECK(is.tellg() == std::streampos{0});

    const std::vector<int> taken = lazy | std::ranges::to<std::vector>();
    CHECK((taken == std::vector<int>{1, 2}));
    CHECK(morfo::read<int>(is) == 3);
    CHECK(morfo::read<std::string>(is) == "tail");

    std::istringstream part{"1 2 3 4"};
    auto first_only = morfo::read<int>(4, part);
    int seen = 0;
    for (int x : first_only | std::views::take(2)) {
        seen += x;
    }
    CHECK(seen == 3);
    CHECK(morfo::read<int>(part) == 3);

    std::istringstream strings{"a b"};
    CHECK((as_vector(morfo::read<std::string>(2, strings)) == std::vector<std::string>{"a", "b"}));

    std::istringstream short_lazy{"1"};
    auto reads_too_far = morfo::read<int>(2, short_lazy);
    auto it = reads_too_far.begin();
    CHECK(*it == 1);
    ++it;
    CHECK(throws_input_error([&] { return *it; }));

    std::istringstream unread{"x"};
    auto none = morfo::read<int>(0, unread);
    CHECK(none.empty());
}

void several_scalars()
{
    std::istringstream two{"1 2.5"};
    const auto [a, b] = morfo::read<int, double>(two);
    CHECK(a == 1);
    CHECK(b == 2.5);

    std::istringstream three{"1 x 3.5"};
    CHECK((morfo::read<int, std::string, double>(three) == std::tuple{1, std::string{"x"}, 3.5}));

    std::istringstream four{"1 2 3 4"};
    CHECK((morfo::read<int, int, int, int>(four) == std::tuple{1, 2, 3, 4}));
    std::istringstream five{"1 2 3 4 5"};
    CHECK((morfo::read<int, int, int, int, int>(five) == std::tuple{1, 2, 3, 4, 5}));
    std::istringstream six{"1 2 3 4 5 6"};
    CHECK((morfo::read<int, int, int, int, int, int>(six) == std::tuple{1, 2, 3, 4, 5, 6}));
    std::istringstream seven{"1 2 3 4 5 6 7"};
    CHECK((morfo::read<int, int, int, int, int, int, int>(seven) == std::tuple{1, 2, 3, 4, 5, 6, 7}));
    std::istringstream eight{"1 2 3 4 5 6 7 8"};
    CHECK((morfo::read<int, long, short, unsigned, double, float, std::string, char>(eight)
           == std::tuple{1, 2L, short{3}, 4U, 5.0, 6.0F, std::string{"7"}, '8'}));

    std::istringstream too_short{"1"};
    CHECK(throws_input_error([&] { return morfo::read<int, int>(too_short); }));
    std::istringstream bad{"1 x"};
    CHECK(throws_input_error([&] { return morfo::read<int, int>(bad); }));
}

template<class C>
void line_container(std::string text, C expected)
{
    {
        std::istringstream is{text};
        const C by_proxy = morfo::readln(is);
        CHECK(by_proxy == expected);
    }
    {
        std::istringstream is{text};
        CHECK(morfo::readln<C>(is) == expected);
    }
}

void line_reads()
{
    line_container<std::vector<int>>("1 2 3\n9", {1, 2, 3});
    line_container<std::deque<int>>("1 2", {1, 2});
    line_container<std::list<int>>("1\t2", {1, 2});
    line_container<std::set<int>>("2 1 2", {1, 2});
    line_container<std::multiset<int>>("2 1 2", {1, 2, 2});
    line_container<std::unordered_set<int>>("2 1 2", {1, 2});
    line_container<std::vector<std::string>>("a b\nc", {"a", "b"});
    line_container<std::vector<double>>("1.5 2", {1.5, 2.0});
    line_container<std::vector<int>>("\n\n  \n 7 8 \n", {7, 8});
    line_container<std::vector<int>>("1 2\r\n3", {1, 2});
    line_container<std::vector<int>>("5", {5});

    std::istringstream a{"1 2"};
    CHECK((morfo::readln<int, std::vector>(a) == std::vector<int>{1, 2}));
    std::istringstream b{"1 2"};
    CHECK((morfo::readln<int, std::set>(b) == std::set<int>{1, 2}));
    std::istringstream c{"x y"};
    CHECK((morfo::readln<std::string, std::list>(c) == std::list<std::string>{"x", "y"}));

    std::istringstream repeated{"1 2\n3\n"};
    const auto first = morfo::readln(repeated);
    static_assert(std::same_as<decltype(first), const readln_proxy>);
    CHECK(first.line == "1 2");
    // A proxy holds the line it was given, so converting twice is not reading twice.
    const std::vector<int> once_more = first;
    const std::vector<int> and_again = first;
    CHECK(once_more == and_again);
    CHECK((morfo::readln<std::vector<int>>(repeated) == std::vector<int>{3}));

    std::istringstream past_end{"   \n"};
    CHECK(throws_input_error([&] { return morfo::readln<std::vector<int>>(past_end); }));
    std::istringstream eof_proxy{""};
    CHECK(throws_input_error([&] { return morfo::readln(eof_proxy); }));
    std::istringstream eof_named{""};
    CHECK(throws_input_error([&] { return morfo::readln<int, std::vector>(eof_named); }));
    std::istringstream eof_lazy{""};
    CHECK(throws_input_error([&] { return morfo::readln<int>(eof_lazy); }));

    std::istringstream bad_eager{"1 x 3"};
    CHECK(throws_input_error([&] { return morfo::readln<std::vector<int>>(bad_eager); }));
    std::istringstream bad_partial{"1 2x"};
    CHECK(throws_input_error([&] { return morfo::readln<std::vector<int>>(bad_partial); }));
    std::istringstream bad_proxy{"x"};
    auto bad_line = morfo::readln(bad_proxy);
    CHECK(throws_input_error([&] { const std::vector<int> v = bad_line; return v; }));
    std::istringstream overflow{"99999999999"};
    CHECK(throws_input_error([&] { return morfo::readln<std::vector<int>>(overflow); }));
}

void line_view_is_lazy()
{
    std::istringstream is{"1 2 x 4\nnext"};
    auto line = morfo::readln<int>(is);
    auto it = line.begin();
    CHECK(it != std::default_sentinel);
    CHECK(*it == 1);
    ++it;
    CHECK(*it == 2);
    // The bad token surfaces when the cursor reaches it, not when the line was read.
    CHECK(throws_input_error([&] { ++it; return 0; }));
    CHECK(morfo::read<std::string>(is) == "next");

    std::istringstream walk{"10 20 30"};
    std::vector<int> walked;
    for (const int x : morfo::readln<int>(walk)) {
        walked.push_back(x);
    }
    CHECK((walked == std::vector<int>{10, 20, 30}));

    std::istringstream strings{"a b"};
    CHECK((as_vector(morfo::readln<std::string>(strings)) == std::vector<std::string>{"a", "b"}));

    std::istringstream doubles{"1.5 2.5"};
    CHECK(morfo::sum(morfo::readln<double>(doubles)) == 4.0);

    std::istringstream blank{"\n\n7\n"};
    CHECK((as_vector(morfo::readln<int>(blank)) == std::vector<int>{7}));

    std::istringstream first_bad{"x 1"};
    auto bad = morfo::readln<int>(first_bad);
    CHECK(throws_input_error([&] { return bad.begin() == std::default_sentinel; }));

    auto direct = line_view<int>{"3 4"};
    CHECK((as_vector(direct) == std::vector<int>{3, 4}));

    auto owned_copy = [] {
        const std::string made = "5 6";
        return line_view<int>{made};
    }();
    CHECK((as_vector(owned_copy) == std::vector<int>{5, 6}));

    auto moved_from = line_view<int>{"8 9"};
    auto moved_to = std::move(moved_from);
    CHECK((as_vector(moved_to) == std::vector<int>{8, 9}));

    const std::vector<int> empty_when_done = line_view<int>{"  "} | std::ranges::to<std::vector>();
    CHECK(empty_when_done.empty());

    line_view<int>::iterator default_built;
    (void)default_built;
    static_assert(std::same_as<std::iter_reference_t<line_view<int>::iterator>, const int&>);
}

void skips()
{
    std::istringstream one{"a b c d"};
    morfo::skip_input(one);
    CHECK(morfo::read<std::string>(one) == "b");
    morfo::skip_input(1, one);
    CHECK(morfo::read<std::string>(one) == "d");
    CHECK(throws_input_error([&] { morfo::skip_input(one); return 0; }));

    std::istringstream zero{"a"};
    morfo::skip_input(0, zero);
    CHECK(morfo::read<std::string>(zero) == "a");

    std::istringstream many{"a b"};
    CHECK(throws_input_error([&] { morfo::skip_input(3, many); return 0; }));

    std::istringstream lines{"one two\n\n  three\nfour\n"};
    morfo::skip_input_ln(lines);
    CHECK(morfo::read<std::string>(lines) == "three");
    // Only blank space is left on that line, so the next non-blank one goes: "four".
    morfo::skip_input_ln(lines);
    CHECK(throws_input_error([&] { morfo::skip_input_ln(lines); return 0; }));

    std::istringstream blank{"\n\n"};
    CHECK(throws_input_error([&] { morfo::skip_input_ln(blank); return 0; }));

    // A skip consumes tokens of any shape, numbers or not.
    std::istringstream junk{"\xFF\xFE 5"};
    morfo::skip_input(junk);
    CHECK(morfo::read<int>(junk) == 5);
}

void tokens_and_lines_together()
{
    std::istringstream is{"1 2\n3 4\n\n5\n"};
    CHECK(morfo::read<int>(is) == 1);
    // The rest of the first line, after a token, is still that line.
    CHECK((morfo::readln<std::vector<int>>(is) == std::vector<int>{2}));
    CHECK((morfo::readln<std::vector<int>>(is) == std::vector<int>{3, 4}));
    CHECK(morfo::read<int>(is) == 5);

    std::istringstream a{"1 2"};
    std::istringstream b{"10 20"};
    CHECK(morfo::read<int>(a) == 1);
    CHECK(morfo::read<int>(b) == 10);
    CHECK(morfo::read<int>(a) == 2);
    CHECK(morfo::read<int>(b) == 20);
}

void hostile_tokens()
{
    const std::string long_token(1 << 20, 'a');
    std::istringstream long_is{long_token + " tail"};
    CHECK(morfo::read<std::string>(long_is) == long_token);
    CHECK(morfo::read<std::string>(long_is) == "tail");

    // A digit string no type can hold does not parse.
    const std::string long_number(1 << 16, '9');
    std::istringstream digits{long_number};
    CHECK(throws_input_error([&] { return morfo::read<int>(digits); }));
    std::istringstream digits_ll{long_number};
    CHECK(throws_input_error([&] { return morfo::read<long long>(digits_ll); }));

    std::string long_line;
    for (int i = 0; i < 100000; ++i) {
        long_line += "1 ";
    }
    std::istringstream line_is{long_line};
    CHECK(morfo::readln<std::vector<int>>(line_is).size() == 100000);

    // A NUL is an ordinary character: it is kept in a string token and breaks a number.
    std::istringstream nul_string{std::string{"a\0b c", 5}};
    CHECK(morfo::read<std::string>(nul_string) == std::string("a\0b", 3));
    std::istringstream nul_number{std::string{"12\0ab", 5}};
    CHECK(throws_input_error([&] { return morfo::read<int>(nul_number); }));
    std::istringstream nul_line{std::string{"1\0 2", 4}};
    CHECK(throws_input_error([&] { return morfo::readln<std::vector<int>>(nul_line); }));

    // Bytes that are not UTF-8 pass through a string token untouched.
    const std::string bad_utf8{"\xFF\xC0\xE2\x82"};
    std::istringstream bytes{bad_utf8};
    CHECK(morfo::read<std::string>(bytes) == bad_utf8);
    std::istringstream bytes_number{bad_utf8};
    CHECK(throws_input_error([&] { return morfo::read<int>(bytes_number); }));

    // Every byte the "C" locale calls whitespace separates tokens.
    std::istringstream ws{"a b\tc\nd\ve\ff\rg"};
    CHECK((morfo::read<std::vector<std::string>>(7, ws) == std::vector<std::string>{"a", "b", "c", "d", "e", "f", "g"}));
}

// Written apart from the library: a decimal integer that fits, or nothing.
std::optional<int> reference_int(std::string_view token)
{
    std::size_t at = 0;
    bool negative = false;
    if (at < token.size() && (token[at] == '+' || token[at] == '-')) {
        negative = token[at] == '-';
        ++at;
    }
    if (at == token.size()) {
        return std::nullopt;
    }
    long long value = 0;
    for (; at < token.size(); ++at) {
        if (token[at] < '0' || token[at] > '9') {
            return std::nullopt;
        }
        value = value * 10 + (token[at] - '0');
        if (value > (1LL << 33)) {
            return std::nullopt;
        }
    }
    const long long signed_value = negative ? -value : value;
    if (signed_value < std::numeric_limits<int>::min() || signed_value > std::numeric_limits<int>::max()) {
        return std::nullopt;
    }
    return static_cast<int>(signed_value);
}

void seeded_tokens_against_a_reference()
{
    const unsigned seed = 20261109;
    std::mt19937 gen{seed};
    constexpr std::string_view alphabet = "0123456789+-.xe";
    int disagreements = 0;
    for (int round = 0; round < 3000; ++round) {
        std::uniform_int_distribution<int> length{1, 12};
        std::uniform_int_distribution<std::size_t> pick{0, alphabet.size() - 1};
        std::string token;
        const int n = length(gen);
        for (int i = 0; i < n; ++i) {
            token.push_back(alphabet[pick(gen)]);
        }
        const auto expected = reference_int(token);
        std::istringstream is{token + " "};
        std::optional<int> got;
        try {
            got = morfo::read<int>(is);
        } catch (const std::runtime_error&) {
        }
        if (got != expected) {
            ++disagreements;
            std::println(std::cerr, "seed {} round {}: token \"{}\"", seed, round, token);
        }
    }
    CHECK(disagreements == 0);

    // The whole-token parser used by the line readers has to agree with it.
    std::mt19937 gen2{seed + 1};
    for (int round = 0; round < 1000; ++round) {
        std::uniform_int_distribution<int> digit{0, 9};
        std::string token;
        const int n = 1 + digit(gen2) % 11;
        for (int i = 0; i < n; ++i) {
            token.push_back(static_cast<char>('0' + digit(gen2)));
        }
        const auto expected = reference_int(token);
        std::optional<int> got;
        std::istringstream line{token + "\n"};
        try {
            const auto values = morfo::readln<std::vector<int>>(line);
            CHECK(values.size() == 1);
            got = values.front();
        } catch (const std::runtime_error&) {
        }
        CHECK(got == expected);
    }
}

// One wording for a read that fails: "morfo:", the token where morfo holds it, and the
// end of input told apart from a token that does not parse.
void failures_say_what_failed()
{
    const std::string end = "morfo: end of input while reading a token";
    const auto cannot = [](std::string_view token) {
        return std::format("morfo: cannot parse \"{}\" from input", token);
    };

    CHECK(reading<int>("abc 5") == cannot("abc"));
    CHECK(reading<int>("12x") == cannot("12x"));
    CHECK(reading<int>("1.5\n") == cannot("1.5"));
    CHECK(reading<int>("-") == cannot("-"));
    CHECK(reading<unsigned>("-1") == cannot("-1"));
    CHECK(reading<int>("99999999999") == cannot("99999999999"));
    CHECK(reading<double>("0x10") == cannot("0x10"));
    CHECK(reading<long double>("1e99999") == cannot("1e99999"));

    for_each_type<int, long long, unsigned, double, bool, char, std::string>([&]<class T>() {
        CHECK(reading<T>("") == end);
        CHECK(reading<T>(" \n\t ") == end);
    });

    // A token the stream's own >> reads is not morfo's to name: a bool, and a number
    // where the caller set the base. The end of input is still told apart, even where
    // >> reaches it in the middle of the token it refuses.
    const std::string unnamed = "morfo: cannot parse a token from input";
    CHECK(reading<bool>("2") == unnamed);
    CHECK(reading<bool>("2 1") == unnamed);
    CHECK(reading<bool>("1x") == unnamed);
    {
        std::istringstream hex{"xyz"};
        hex >> std::hex;
        CHECK(message_of([&] { return morfo::read<int>(hex); }) == unnamed);
        std::istringstream past{"ff"};
        past >> std::hex;
        CHECK(morfo::read<int>(past) == 255);
        CHECK(message_of([&] { return morfo::read<int>(past); }) == end);
    }

    // The stream is left failed at its end, as >> leaves it.
    {
        std::istringstream is{"1"};
        CHECK(morfo::read<bool>(is));
        CHECK(message_of([&] { return morfo::read<bool>(is); }) == end);
        CHECK(is.fail());
    }

    {
        std::istringstream is{"1 2"};
        CHECK(message_of([&] { return morfo::read<std::vector<int>>(3, is); }) == end);
        std::istringstream bad{"1 x 3"};
        CHECK(message_of([&] { return morfo::read<std::vector<int>>(3, bad); }) == cannot("x"));
        CHECK(morfo::read<int>(bad) == 3);
    }
    {
        std::istringstream is{"1 x 3\n"};
        CHECK(message_of([&] { return morfo::readln<std::vector<int>>(is); }) == cannot("x"));
        CHECK(message_of([&] { return morfo::readln<std::vector<int>>(is); })
              == "morfo: end of input while reading a line");
    }
    {
        std::istringstream is{"1"};
        morfo::skip_input(is);
        CHECK(message_of([&] { morfo::skip_input(is); return 0; })
              == "morfo: end of input while skipping a token");
    }
}

void default_stream_is_cin()
{
    {
        const cin_from in{"1 2.5 x 4 5 6 7 8 9 10 11 12 13 14 15"};
        CHECK(morfo::read<int>() == 1);
        const double proxy = morfo::read();
        CHECK(proxy == 2.5);
        CHECK(morfo::read<std::string>() == "x");
        const std::vector<int> by_proxy = morfo::read(2);
        CHECK((by_proxy == std::vector<int>{4, 5}));
        const std::vector<int> lazy = morfo::read<int>(2) | std::ranges::to<std::vector>();
        CHECK((lazy == std::vector<int>{6, 7}));
        CHECK((morfo::read<std::vector<int>>(1) == std::vector<int>{8}));
        CHECK((morfo::read<int, std::vector>(1) == std::vector<int>{9}));
        CHECK((morfo::read<int, int>() == std::tuple{10, 11}));
        morfo::skip_input();
        morfo::skip_input(1);
        CHECK(morfo::read<int>() == 14);
    }
    {
        const cin_from in{"1 2\n3 4\n5 6\n7 8\nskip me\n9"};
        const std::vector<int> by_proxy = morfo::readln();
        CHECK((by_proxy == std::vector<int>{1, 2}));
        CHECK((morfo::readln<std::vector<int>>() == std::vector<int>{3, 4}));
        CHECK((morfo::readln<int, std::vector>() == std::vector<int>{5, 6}));
        CHECK((as_vector(morfo::readln<int>()) == std::vector<int>{7, 8}));
        morfo::skip_input_ln();
        CHECK(morfo::read<int>() == 9);
    }
    {
        const cout_captured out;
        morfo::print(std::vector<int>{1, 2});
        morfo::println(std::vector<int>{3});
        CHECK(out.text() == "1 2\n3\n");
    }
}

void printing()
{
    const auto printed = [](auto&&... args) {
        std::ostringstream os;
        morfo::print(std::forward<decltype(args)>(args)..., os);
        return os.str();
    };
    const auto printed_ln = [](auto&&... args) {
        std::ostringstream os;
        morfo::println(std::forward<decltype(args)>(args)..., os);
        return os.str();
    };

    CHECK(printed(std::vector<int>{1, 2, 3}, " ") == "1 2 3\n");
    CHECK(printed(std::vector<int>{1, 2, 3}, ", ") == "1, 2, 3\n");
    CHECK(printed(std::vector<int>{1, 2}, "") == "12\n");
    CHECK(printed(std::vector<int>{}, " ") == "\n");
    CHECK(printed(std::vector<int>{7}, " ") == "7\n");
    CHECK(printed(std::list<std::string>{"a", "b"}, "-") == "a-b\n");
    CHECK(printed(std::set<int>{2, 1}, " ") == "1 2\n");
    CHECK(printed(std::vector<char>{'x', 'y'}, " ") == "x y\n");
    CHECK(printed(std::vector<double>{1.5, 2.0}, " ") == "1.5 2\n");
    CHECK(printed(std::array<int, 2>{1, 2}, " ") == "1 2\n");
    CHECK(printed(std::vector<point>{{1, 2}}, " ") == "1:2\n");
    CHECK(printed(std::views::iota(1, 4), " ") == "1 2 3\n");
    CHECK(printed(std::views::iota(1, 4) | std::views::transform([](int x) { return x * 2; }), " ") == "2 4 6\n");
    CHECK(printed(once<int>({1, 2}), " ") == "1 2\n");
    CHECK(printed(std::vector<int>{1, 2}, std::string_view{"a\0b", 3}) == std::string("1a\0b2\n", 6));
    const int raw[]{3, 4};
    CHECK(printed(raw, " ") == "3 4\n");

    std::ostringstream hex;
    hex << std::hex;
    morfo::print(std::vector<int>{255}, " ", hex);
    CHECK(hex.str() == "ff\n");

    // A bool is what the stream writes, 1 and 0 as it is made, which is what
    // read<bool> takes back. A caller who set std::boolalpha gets the words,
    // in both directions.
    CHECK(printed(std::vector<bool>{true, false}, " ") == "1 0\n");
    CHECK(printed(std::array<bool, 2>{false, true}, " ") == "0 1\n");
    CHECK(printed_ln(std::vector<bool>{true, false}) == "1\n0\n");
    std::ostringstream words;
    words << std::boolalpha;
    morfo::print(std::vector<bool>{true, false}, " ", words);
    morfo::println(std::array<bool, 1>{true}, words);
    CHECK(words.str() == "true false\ntrue\n");
    std::istringstream printed_bits{printed(std::vector<bool>{true, false, true}, " ")};
    CHECK((morfo::read<std::vector<bool>>(3, printed_bits) == std::vector<bool>{true, false, true}));
    std::istringstream printed_words{words.str()};
    printed_words >> std::boolalpha;
    CHECK((morfo::read<std::vector<bool>>(3, printed_words) == std::vector<bool>{true, false, true}));

    CHECK(printed_ln(std::vector<int>{1, 2}) == "1\n2\n");
    CHECK(printed_ln(std::vector<int>{}).empty());
    CHECK(printed_ln(std::list<std::string>{"a"}) == "a\n");
    CHECK(printed_ln(std::set<int>{2, 1}) == "1\n2\n");
    CHECK(printed_ln(std::vector<double>{0.5}) == "0.5\n");
    CHECK(printed_ln(std::views::iota(0, 2)) == "0\n1\n");
    CHECK(printed_ln(once<int>({4})) == "4\n");
    CHECK(printed_ln(std::vector<point>{{3, 4}}) == "3:4\n");

    // One pass over a single-pass range.
    auto single = once<int>({1, 2, 3});
    std::ostringstream one_pass_output;
    morfo::print(single, " ", one_pass_output);
    CHECK(single.begins() == 1);
    CHECK(single.position() == 3);

    // The input is read, not consumed.
    const std::vector<int> input{1, 2};
    (void)printed(input, " ");
    (void)printed_ln(input);
    CHECK((input == std::vector<int>{1, 2}));
}

} // namespace

int main()
{
    scalars();
    bools_and_chars();
    the_scalar_proxy();
    counted_reads();
    the_lazy_count();
    several_scalars();
    line_reads();
    line_view_is_lazy();
    skips();
    tokens_and_lines_together();
    hostile_tokens();
    seeded_tokens_against_a_reference();
    failures_say_what_failed();
    default_stream_is_cin();
    printing();
    return morfo_test::report();
}
