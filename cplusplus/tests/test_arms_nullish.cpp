// The or_if_nullptr overloads and each kind of value or_if_falsy distinguishes.
// The shared table only reaches int and strings.
import std;
import morfo;

#include "test_support.hpp"

using support::for_each_type;

namespace {

template<class... Ts>
concept can_or_if_nullptr = requires(const Ts&... xs) { morfo::or_if_nullptr(xs...); };
template<class... Ts>
concept can_or_if_falsy = requires(const Ts&... xs) { morfo::or_if_falsy(xs...); };

struct base {};
struct derived : base {};

int global_zero = 0;

int* some_int(int& x)
{
    return &x;
}

int twice(int x)
{
    return 2 * x;
}

int thrice(int x)
{
    return 3 * x;
}

static_assert(!can_or_if_nullptr<int*>);
static_assert(!can_or_if_nullptr<std::optional<int>>);
static_assert(!can_or_if_nullptr<int>);
static_assert(!can_or_if_falsy<int>);
static_assert(can_or_if_falsy<int, int>);

static_assert(std::same_as<decltype(morfo::or_if_nullptr(static_cast<int*>(nullptr), static_cast<int*>(nullptr))), int*>);
static_assert(std::same_as<decltype(morfo::or_if_nullptr(static_cast<const int*>(nullptr), nullptr)), const int*>);
static_assert(std::same_as<decltype(morfo::or_if_nullptr(std::optional<int>{}, 1)), int>);
static_assert(std::same_as<decltype(morfo::or_if_nullptr(std::optional<int>{}, std::optional<int>{})), std::optional<int>>);
static_assert(std::same_as<decltype(morfo::or_if_nullptr(std::optional<int>{}, std::optional<int>{}, 1)), int>);
static_assert(std::same_as<decltype(morfo::or_if_nullptr(std::optional<int>{}, std::optional<int>{}, std::optional<int>{})), std::optional<int>>);
static_assert(std::same_as<decltype(morfo::or_if_nullptr(1, 2)), int>);

// A pointer and a pointer it cannot convert to is no viable overload.
static_assert(can_or_if_nullptr<base*, derived*>);
static_assert(!can_or_if_nullptr<derived*, base*>);
static_assert(!can_or_if_nullptr<std::optional<int>, std::nullopt_t>);
// Every argument after the first converts to the first's result type.
static_assert(!can_or_if_falsy<const char*, std::string>);
static_assert(!can_or_if_falsy<int, std::string>);

void pointers()
{
    int a = 1;
    int b = 2;
    int* none = nullptr;
    CHECK(morfo::or_if_nullptr(&a, &b) == &a);
    CHECK(morfo::or_if_nullptr(none, &b) == &b);
    CHECK(morfo::or_if_nullptr(none, none) == nullptr);
    CHECK(morfo::or_if_nullptr(none, none, &a) == &a);
    CHECK(morfo::or_if_nullptr(none, nullptr, &a) == &a);
    CHECK(morfo::or_if_nullptr(none, nullptr, none, nullptr) == nullptr);
    CHECK(morfo::or_if_nullptr(none, &b, &a, none, &a) == &b);

    // A pointer's target does not matter: a pointer to zero is a value.
    CHECK(morfo::or_if_nullptr(&global_zero, &b) == &global_zero);

    const int* const_none = nullptr;
    CHECK(morfo::or_if_nullptr(const_none, &b) == &b);

    derived d;
    base* no_base = nullptr;
    derived* some_derived = &d;
    CHECK(morfo::or_if_nullptr(no_base, some_derived) == static_cast<base*>(&d));

    void* no_void = nullptr;
    CHECK(morfo::or_if_nullptr(no_void, static_cast<void*>(&a)) == static_cast<void*>(&a));

    int (*no_function)(int) = nullptr;
    CHECK(morfo::or_if_nullptr(no_function, &twice) == &twice);
    CHECK(morfo::or_if_nullptr(&thrice, &twice) == &thrice);
    CHECK(morfo::or_if_nullptr(no_function, &twice)(4) == 8);

    // A literal decays through the by-value parameter, to the pointer arm.
    const char* first = morfo::or_if_nullptr("first", "second");
    CHECK(std::string_view{first} == "first");
    const char* no_string = nullptr;
    CHECK(std::string_view{morfo::or_if_nullptr(no_string, "second")} == "second");
}

void optional_with_a_plain_fallback()
{
    const std::optional<int> none;
    const std::optional<int> seven{7};
    const std::optional<int> zero{0};
    CHECK(morfo::or_if_nullptr(none, 3) == 3);
    CHECK(morfo::or_if_nullptr(seven, 3) == 7);
    CHECK(morfo::or_if_nullptr(zero, 3) == 0);

    const std::optional<long long> wide;
    CHECK(morfo::or_if_nullptr(wide, 5) == 5LL);
    static_assert(std::same_as<decltype(morfo::or_if_nullptr(wide, 5)), long long>);

    const std::optional<std::string> empty_name{std::string{}};
    const std::optional<std::string> no_name;
    CHECK(morfo::or_if_nullptr(empty_name, std::string{"x"}).empty());
    CHECK(morfo::or_if_nullptr(no_name, std::string{"x"}) == "x");

    CHECK(morfo::or_if_nullptr(std::optional<bool>{false}, true) == false);
    CHECK(morfo::or_if_nullptr(std::optional<bool>{}, true) == true);
}

void optional_throughout()
{
    const std::optional<int> none;
    const std::optional<int> two{2};
    const std::optional<int> three{3};

    const auto engaged = morfo::or_if_nullptr(two, three);
    CHECK(engaged == 2);
    const auto second = morfo::or_if_nullptr(none, three);
    CHECK(second == 3);
    const auto nothing = morfo::or_if_nullptr(none, none);
    CHECK(!nothing.has_value());

    CHECK(morfo::or_if_nullptr(none, none, three) == 3);
    CHECK(!morfo::or_if_nullptr(none, none, none, none, none).has_value());
    CHECK(morfo::or_if_nullptr(none, two, none, three) == 2);

    // Three or more ending in a plain value settle to that value's type, from any position.
    CHECK(morfo::or_if_nullptr(none, none, 5) == 5);
    CHECK(morfo::or_if_nullptr(two, none, 5) == 2);
    CHECK(morfo::or_if_nullptr(none, two, 5) == 2);
    CHECK(morfo::or_if_nullptr(none, none, none, none, 9) == 9);
    CHECK(morfo::or_if_nullptr(none, none, none, three, 9) == 3);
    static_assert(std::same_as<decltype(morfo::or_if_nullptr(none, none, none, 1)), int>);
    static_assert(std::same_as<decltype(morfo::or_if_nullptr(none, none, none, none)), std::optional<int>>);

    // An engaged falsy value is present, and wins.
    CHECK(morfo::or_if_nullptr(std::optional<int>{0}, three, none) == 0);
}

void plain_values_are_never_null()
{
    CHECK(morfo::or_if_nullptr(0, 5) == 0);
    CHECK(morfo::or_if_nullptr(0.0, 5.0) == 0.0);
    CHECK(morfo::or_if_nullptr(false, true) == false);
    CHECK(morfo::or_if_nullptr(std::string{}, std::string{"x"}).empty());
    CHECK(morfo::or_if_nullptr(std::vector<int>{}, std::vector<int>{1}).empty());
    CHECK(morfo::or_if_nullptr(3, 4, 5, 6) == 3);
    // Only the first has to be plain: it is already the answer.
    CHECK(morfo::or_if_nullptr(3, "ignored", 2.5) == 3);
    static_assert(std::same_as<decltype(morfo::or_if_nullptr(std::string{}, 1)), std::string>);
}

template<class T>
void numeric_arm()
{
    static_assert(std::same_as<decltype(morfo::or_if_falsy(T{}, T{})), T>);
    CHECK(morfo::or_if_falsy(T{0}, T{5}) == T{5});
    CHECK(morfo::or_if_falsy(T{3}, T{5}) == T{3});
    CHECK(morfo::or_if_falsy(T{0}, T{0}, T{7}) == T{7});
    CHECK(morfo::or_if_falsy(T{0}, T{0}) == T{0});
}

void floats_and_bools()
{
    CHECK(morfo::or_if_falsy(0.0, 1.5) == 1.5);
    CHECK(morfo::or_if_falsy(-0.0, 1.5) == 1.5);
    CHECK(morfo::or_if_falsy(0.0F, 1.5F) == 1.5F);
    CHECK(morfo::or_if_falsy(-0.0F, 1.5F) == 1.5F);
    CHECK(morfo::or_if_falsy(0.0L, 1.5L) == 1.5L);
    CHECK(morfo::or_if_falsy(2.5, 1.5) == 2.5);

    // NaN is truthy in all ten ports.
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(std::isnan(morfo::or_if_falsy(nan, 1.5)));
    CHECK(std::isnan(morfo::or_if_falsy(0.0, nan)));
    const float nanf = std::numeric_limits<float>::quiet_NaN();
    CHECK(std::isnan(morfo::or_if_falsy(nanf, 1.5F)));
    CHECK(morfo::or_if_falsy(std::numeric_limits<double>::infinity(), 1.5) == std::numeric_limits<double>::infinity());

    CHECK(morfo::or_if_falsy(false, true) == true);
    CHECK(morfo::or_if_falsy(true, false) == true);
    CHECK(morfo::or_if_falsy(false, false) == false);
    static_assert(std::same_as<decltype(morfo::or_if_falsy(false, true)), bool>);

    CHECK(morfo::or_if_falsy('\0', 'x') == 'x');
    CHECK(morfo::or_if_falsy('0', 'x') == '0');
}

void the_null_kinds()
{
    CHECK(morfo::or_if_falsy(nullptr, nullptr) == nullptr);
    static_assert(std::same_as<decltype(morfo::or_if_falsy(nullptr, nullptr)), std::nullptr_t>);
    const auto null_result = morfo::or_if_falsy(std::nullopt, std::nullopt);
    static_assert(std::same_as<decltype(null_result), const std::nullopt_t>);

    const std::optional<int> none;
    const std::optional<int> zero{0};
    CHECK(morfo::or_if_falsy(none, std::optional<int>{4}) == 4);
    CHECK(morfo::or_if_falsy(none, 4) == 4);
    CHECK(morfo::or_if_falsy(none, std::nullopt) == none);
    CHECK(morfo::or_if_falsy(zero, 4) == 0);
    CHECK(morfo::or_if_falsy(std::optional<std::string>{}, std::string{"a"}) == "a");
    CHECK(morfo::or_if_falsy(std::optional<std::string>{""}, std::string{"a"}).value().empty());
}

void strings()
{
    using namespace std::string_view_literals;
    CHECK(morfo::or_if_falsy(std::string{}, std::string{"x"}) == "x");
    CHECK(morfo::or_if_falsy(std::string{"a"}, std::string{"x"}) == "a");
    CHECK(morfo::or_if_falsy(std::string{}, "x") == "x");
    CHECK(morfo::or_if_falsy(std::string{}, "", "x") == "x");
    CHECK(morfo::or_if_falsy(std::string{}, "") == "");
    static_assert(std::same_as<decltype(morfo::or_if_falsy(std::string{}, "x")), std::string>);

    CHECK(morfo::or_if_falsy(""sv, "x"sv) == "x");
    CHECK(morfo::or_if_falsy("a"sv, "x"sv) == "a");
    static_assert(std::same_as<decltype(morfo::or_if_falsy("a"sv, "x"sv)), std::string_view>);

    CHECK(std::string_view{morfo::or_if_falsy("", "x")} == "x");
    CHECK(std::string_view{morfo::or_if_falsy("a", "x")} == "a");
    CHECK(std::string_view{morfo::or_if_falsy("", "")}.empty());
    static_assert(std::same_as<decltype(morfo::or_if_falsy("a", "bcd")), const char*>);

    const char* nothing = nullptr;
    const char* blank = "";
    const char* word = "w";
    CHECK(std::string_view{morfo::or_if_falsy(nothing, "x")} == "x");
    CHECK(std::string_view{morfo::or_if_falsy(blank, "x")} == "x");
    CHECK(std::string_view{morfo::or_if_falsy(word, "x")} == "w");
    CHECK(std::string_view{morfo::or_if_falsy(nothing, blank, word)} == "w");

    char mutable_blank[1]{};
    char mutable_word[2]{'y'};
    char* mutable_pointer = mutable_blank;
    CHECK(morfo::or_if_falsy(mutable_pointer, static_cast<char*>(mutable_word)) == mutable_word);
    CHECK(std::string_view{morfo::or_if_falsy(mutable_blank, "x")} == "x");

    // Tested in its own type: the literal " " is not the empty string.
    CHECK(morfo::or_if_falsy(std::string{}, " ", "x") == " ");
}

void other_pointers()
{
    int a = 1;
    int b = 0;
    int* none = nullptr;
    CHECK(morfo::or_if_falsy(none, &a) == &a);
    CHECK(morfo::or_if_falsy(&b, &a) == &b);
    CHECK(morfo::or_if_falsy(none, none) == nullptr);
    CHECK(morfo::or_if_falsy(none, nullptr) == nullptr);
    const int* const_none = nullptr;
    CHECK(morfo::or_if_falsy(const_none, &a) == &a);
}

template<class C>
void container_arm(C empty, C filled)
{
    static_assert(std::same_as<decltype(morfo::or_if_falsy(empty, filled)), C>);
    CHECK(morfo::or_if_falsy(empty, filled) == filled);
    CHECK(morfo::or_if_falsy(filled, empty) == filled);
    CHECK(morfo::or_if_falsy(empty, empty) == empty);
    CHECK(morfo::or_if_falsy(empty, empty, filled) == filled);
}

void containers()
{
    container_arm<std::vector<int>>({}, {1});
    container_arm<std::list<int>>({}, {1});
    container_arm<std::deque<int>>({}, {1});
    container_arm<std::forward_list<int>>({}, {1});
    container_arm<std::set<int>>({}, {1});
    container_arm<std::multiset<int>>({}, {1});
    container_arm<std::unordered_set<int>>({}, {1});
    container_arm<std::map<int, int>>({}, {{1, 2}});
    container_arm<std::unordered_map<int, int>>({}, {{1, 2}});
    container_arm<std::flat_set<int>>({}, {1});
    container_arm<std::wstring>({}, L"w");

    // A container holding only falsy values still has something in it.
    CHECK((morfo::or_if_falsy(std::vector<int>{0}, std::vector<int>{1}) == std::vector<int>{0}));

    CHECK((morfo::or_if_falsy(std::array<int, 0>{}, std::array<int, 0>{}).empty()));
    CHECK((morfo::or_if_falsy(std::array<int, 1>{4}, std::array<int, 1>{5})[0] == 4));

    const int raw[]{1, 2};
    int fallback[2]{3, 4};
    CHECK(morfo::or_if_falsy(raw, fallback) == raw);
    static_assert(std::same_as<decltype(morfo::or_if_falsy(raw, fallback)), const int*>);

    const std::vector<int> some{1};
    CHECK(morfo::or_if_falsy(std::span<const int>{}, std::span<const int>{some}).size() == 1);
    CHECK(morfo::or_if_falsy(std::span<const int>{some}, std::span<const int>{}).size() == 1);

    CHECK(morfo::or_if_falsy(std::views::iota(0, 0), std::views::iota(3, 5)).front() == 3);
    CHECK(morfo::or_if_falsy(std::views::iota(1, 2), std::views::iota(3, 5)).front() == 1);
}

struct a_class {
    int value;
    bool operator==(const a_class&) const = default;
};

void other_objects_are_truthy()
{
    CHECK(morfo::or_if_falsy(a_class{0}, a_class{1}) == a_class{0});
    CHECK((morfo::or_if_falsy(std::pair{0, 0}, std::pair{1, 1}) == std::pair{0, 0}));
    CHECK((morfo::or_if_falsy(std::tuple{0}, std::tuple{1}) == std::tuple{0}));
}

void conversions_follow_the_first_argument()
{
    // Only the first deduces, and the winner is converted to its type.
    CHECK(morfo::or_if_falsy(0, 1.5) == 1);
    static_assert(std::same_as<decltype(morfo::or_if_falsy(0, 1.5)), int>);
    CHECK(morfo::or_if_falsy(0.0, 3) == 3.0);
    static_assert(std::same_as<decltype(morfo::or_if_falsy(0.0, 3)), double>);
    CHECK(morfo::or_if_falsy(0, 0LL, 7L) == 7);
    CHECK(morfo::or_if_falsy(false, 2) == true);
}

void arities()
{
    CHECK(morfo::or_if_falsy(0, 0, 0, 0, 0, 0, 0, 8) == 8);
    CHECK(morfo::or_if_falsy(0, 0, 3, 0, 0, 0, 0, 8) == 3);
    CHECK(morfo::or_if_falsy(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16) == 1);
    CHECK(morfo::or_if_falsy(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 16) == 16);

    int a = 1;
    int* none = nullptr;
    CHECK(morfo::or_if_nullptr(none, none, none, none, none, none, none, none, none, none, none, none, &a) == &a);
    const std::optional<int> e;
    CHECK(morfo::or_if_nullptr(e, e, e, e, e, e, e, e, e, e, e, e, e, e, 4) == 4);
    CHECK(morfo::or_if_nullptr(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12) == 1);
}

// Counts its copies, to hold the promise that the losers are not copied.
struct copy_counted {
    static inline int copies = 0;
    int value = 0;
    copy_counted() = default;
    explicit copy_counted(int v) : value(v) {}
    copy_counted(const copy_counted& other) : value(other.value) { ++copies; }
    copy_counted& operator=(const copy_counted&) = default;
};

void only_the_winner_is_copied()
{
    const copy_counted a{1};
    const copy_counted b{2};
    const copy_counted c{3};

    copy_counted::copies = 0;
    const copy_counted won = morfo::or_if_falsy(a, b, c);
    CHECK(won.value == 1);
    CHECK(copy_counted::copies == 1);

    copy_counted::copies = 0;
    const copy_counted plain = morfo::or_if_nullptr(a, b, c);
    CHECK(plain.value == 1);
    CHECK(copy_counted::copies == 1);
}

void the_arguments_are_left_alone()
{
    std::vector<int> empty_one;
    const std::vector<int> filled{1, 2};
    std::string text = "abc";
    (void)morfo::or_if_falsy(empty_one, filled);
    (void)morfo::or_if_falsy(text, std::string{"d"});
    CHECK(empty_one.empty());
    CHECK((filled == std::vector<int>{1, 2}));
    CHECK(text == "abc");
    int x = 3;
    int* p = some_int(x);
    (void)morfo::or_if_nullptr(p, p);
    CHECK(*p == 3);
}

} // namespace

int main()
{
    pointers();
    optional_with_a_plain_fallback();
    optional_throughout();
    plain_values_are_never_null();
    for_each_type<signed char, unsigned char, char, short, unsigned short, int, unsigned, long, unsigned long,
                  long long, unsigned long long, float, double, long double>([]<class T>() { numeric_arm<T>(); });
    floats_and_bools();
    the_null_kinds();
    strings();
    other_pointers();
    containers();
    other_objects_are_truthy();
    conversions_follow_the_first_argument();
    arities();
    only_the_winner_is_copied();
    the_arguments_are_left_alone();
    return morfo_test::report();
}
