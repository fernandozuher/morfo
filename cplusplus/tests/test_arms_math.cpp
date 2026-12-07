// Every arm of the math templates: each integer width and signedness a concept
// admits, the floats where they are admitted, the range shapes each takes, and
// what the concepts turn away. The shared table only reaches int and double.
import std;
import morfo;

#include "test_support.hpp"

using support::for_each_type;
using support::once;

namespace {

template<class R>
concept can_sum = requires(R&& r) { morfo::sum(std::forward<R>(r)); };
template<class R>
concept can_gcd = requires(R&& r) { morfo::gcd(std::forward<R>(r)); };
template<class R>
concept can_lcm = requires(R&& r) { morfo::lcm(std::forward<R>(r)); };
template<class T>
concept can_sign = requires(T v) { morfo::sign(v); };
template<class B, class E, class M>
concept can_mod_pow = requires(B b, E e, M m) { morfo::mod_pow(b, e, m); };

__extension__ using int128 = __int128;
__extension__ using uint128 = unsigned __int128;

static_assert(!can_sum<std::vector<bool>&>);
static_assert(!can_sum<std::vector<std::string>&>);
static_assert(!can_sum<std::vector<std::vector<int>>&>);
static_assert(!can_sum<int>);
static_assert(can_sum<std::vector<float>&>);
static_assert(can_sum<std::vector<double>&>);
static_assert(can_sum<std::vector<long double>&>);

static_assert(!can_gcd<std::vector<bool>&>);
static_assert(!can_gcd<std::vector<float>&>);
static_assert(!can_gcd<std::vector<double>&>);
static_assert(!can_gcd<std::vector<std::string>&>);
static_assert(!can_lcm<std::vector<bool>&>);
static_assert(!can_lcm<std::vector<float>&>);
static_assert(!can_lcm<std::vector<double>&>);

static_assert(!can_sign<bool>);
static_assert(!can_sign<float>);
static_assert(!can_sign<double>);
static_assert(!can_sign<std::string>);

static_assert(!can_mod_pow<bool, int, int>);
static_assert(!can_mod_pow<int, bool, int>);
static_assert(!can_mod_pow<int, int, bool>);
static_assert(!can_mod_pow<double, int, int>);
static_assert(!can_mod_pow<int, double, int>);
static_assert(!can_mod_pow<int, int, double>);
static_assert(!can_mod_pow<int128, int, int>);
static_assert(!can_mod_pow<int, uint128, int>);
static_assert(!can_mod_pow<int, int, int128>);

static_assert(std::same_as<decltype(morfo::sign(short{1})), int>);
static_assert(std::same_as<decltype(morfo::sign(1ULL)), int>);
static_assert(noexcept(morfo::sign(1)));
static_assert(noexcept(morfo::mod_pow(1, 1, 1)));

static_assert(std::same_as<decltype(morfo::mod_pow(short{1}, 1LL, short{1})), short>);
static_assert(std::same_as<decltype(morfo::mod_pow(1, 1, 1LL)), long long>);
static_assert(std::same_as<decltype(morfo::mod_pow(1LL, 1, 1)), long long>);
static_assert(std::same_as<decltype(morfo::mod_pow(1, 1, 1u)), unsigned>);
static_assert(std::same_as<decltype(morfo::mod_pow(char{1}, 1, short{1})), int>);
static_assert(std::same_as<decltype(morfo::mod_pow(1ULL, 1, 1LL)), unsigned long long>);

static_assert(morfo::sign(-5) == -1);
static_assert(morfo::sign(0) == 0);
static_assert(morfo::sign(7U) == 1);
static_assert(morfo::mod_pow(2, 10, 1000) == 24);
static_assert(morfo::mod_pow(-2, 3, 5) == 2);

template<class T, class R>
void check_fold_shapes(R&& shape, T sum, T gcd, T lcm)
{
    CHECK(morfo::sum(shape) == sum);
    CHECK(morfo::gcd(shape) == gcd);
    CHECK(morfo::lcm(shape) == lcm);
}

template<class T>
void integer_arm()
{
    using V = std::vector<T>;
    static_assert(std::same_as<decltype(morfo::sum(std::declval<V&>())), T>);
    static_assert(std::same_as<decltype(morfo::gcd(std::declval<V&>())), T>);
    static_assert(std::same_as<decltype(morfo::lcm(std::declval<V&>())), T>);

    const V values{T{12}, T{18}, T{6}};
    const T sum{36};
    const T gcd{6};
    const T lcm{36};

    check_fold_shapes<T>(values, sum, gcd, lcm);
    check_fold_shapes<T>(std::list<T>(values.begin(), values.end()), sum, gcd, lcm);
    check_fold_shapes<T>(std::deque<T>(values.begin(), values.end()), sum, gcd, lcm);
    check_fold_shapes<T>(std::set<T>(values.begin(), values.end()), sum, gcd, lcm);
    check_fold_shapes<T>(std::multiset<T>(values.begin(), values.end()), sum, gcd, lcm);
    check_fold_shapes<T>(std::array<T, 3>{T{12}, T{18}, T{6}}, sum, gcd, lcm);
    check_fold_shapes<T>(std::span<const T>{values}, sum, gcd, lcm);
    const T c_array[]{T{12}, T{18}, T{6}};
    check_fold_shapes<T>(c_array, sum, gcd, lcm);
    check_fold_shapes<T>(values | std::views::reverse, sum, gcd, lcm);
    check_fold_shapes<T>(values | std::views::transform([](T x) { return x; }), sum, gcd, lcm);
    CHECK(morfo::sum(once<T>({T{12}, T{18}, T{6}})) == sum);
    CHECK(morfo::gcd(once<T>({T{12}, T{18}, T{6}})) == gcd);
    CHECK(morfo::lcm(once<T>({T{12}, T{18}, T{6}})) == lcm);

    const V none;
    CHECK(morfo::sum(none) == T{0});
    CHECK(morfo::gcd(none) == T{0});
    CHECK(morfo::lcm(none) == T{1});

    const V with_zero{T{4}, T{0}, T{6}};
    CHECK(morfo::gcd(with_zero) == T{2});
    CHECK(morfo::lcm(with_zero) == T{0});

    CHECK(morfo::sign(T{0}) == 0);
    CHECK(morfo::sign(T{9}) == 1);
    if constexpr (std::is_signed_v<T>) {
        const V negative{static_cast<T>(-4), T{6}};
        CHECK(morfo::sum(negative) == T{2});
        CHECK(morfo::gcd(negative) == T{2});
        CHECK(morfo::lcm(negative) == T{12});
        CHECK(morfo::sign(static_cast<T>(-9)) == -1);
    }

    CHECK(morfo::mod_pow(T{3}, T{4}, T{7}) == T{4});
    CHECK(morfo::mod_pow(T{3}, T{0}, T{7}) == T{1});
    CHECK(morfo::mod_pow(T{3}, T{4}, T{1}) == T{0});
    if constexpr (std::is_signed_v<T>) {
        CHECK(morfo::mod_pow(static_cast<T>(-2), T{3}, T{5}) == T{2});
    }
}

// Base, exponent and modulus are three independent type parameters.
template<class B, class M>
void mod_pow_base_and_mod()
{
    using R = std::common_type_t<B, M>;
    static_assert(std::same_as<decltype(morfo::mod_pow(B{3}, 4, M{7})), R>);
    CHECK(morfo::mod_pow(B{3}, 4, M{7}) == R{4});
    if constexpr (std::is_signed_v<B>) {
        CHECK(morfo::mod_pow(static_cast<B>(-2), 3, M{5}) == R{2});
    }
}

template<class E>
void mod_pow_exponent()
{
    CHECK(morfo::mod_pow(3, E{4}, 7) == 4);
    CHECK(morfo::mod_pow(3, E{0}, 7) == 1);
}

void float_arms()
{
    // Exact, not a plain loop: a float loop drops the 1 against 1e8 and gives 0.
    const std::vector<float> floats{1e8F, 1.0F, -1e8F};
    CHECK(morfo::sum(floats) == 1.0F);
    static_assert(std::same_as<decltype(morfo::sum(floats)), float>);

    const std::vector<double> doubles{0.1, 0.2, 0.3};
    CHECK(morfo::sum(doubles) == 0.6);
    static_assert(std::same_as<decltype(morfo::sum(doubles)), double>);

    const std::vector<long double> longs{1.0L, 2.5L, -0.5L};
    CHECK(morfo::sum(longs) == 3.0L);
    static_assert(std::same_as<decltype(morfo::sum(longs)), long double>);

    CHECK(morfo::sum(std::vector<float>{}) == 0.0F);
    CHECK(morfo::sum(std::vector<double>{}) == 0.0);
    CHECK(morfo::sum(std::vector<long double>{}) == 0.0L);

    CHECK(morfo::sum(std::list<double>{0.1, 0.2, 0.3}) == 0.6);
    CHECK(morfo::sum(std::deque<float>{1.5F, 2.5F}) == 4.0F);
    CHECK(morfo::sum(std::set<double>{0.5, 1.5}) == 2.0);
    CHECK(morfo::sum(once<double>({0.1, 0.2, 0.3})) == 0.6);
    CHECK(morfo::sum(doubles | std::views::take(2)) == 0.1 + 0.2);
    const double raw[]{1e100, 1.0, -1e100};
    CHECK(morfo::sum(raw) == 1.0);
}

void char_range_shapes()
{
    // A string is a range of char, so the integral arms admit it.
    CHECK(morfo::sum(std::string{"\x01\x02\x03"}) == char{6});
    CHECK(morfo::gcd(std::string{"\x04\x06"}) == char{2});
    CHECK(morfo::lcm(std::string{"\x04\x06"}) == char{12});
    CHECK(morfo::sum(std::string_view{"\x01\x02"}) == char{3});
}

void views_of_generated_values()
{
    CHECK(morfo::sum(std::views::iota(1, 5)) == 10);
    CHECK(morfo::gcd(std::views::iota(1, 5)) == 1);
    CHECK(morfo::lcm(std::views::iota(1, 5)) == 12);
    const auto multiples = std::views::iota(1, 5) | std::views::transform([](int x) { return x * 6; });
    CHECK(morfo::gcd(multiples) == 6);
    CHECK(morfo::sum(std::views::repeat(2, 4)) == 8);
    auto evens = std::views::iota(1, 9) | std::views::filter([](int x) { return x % 2 == 0; });
    CHECK(morfo::lcm(evens) == 24);
}

void mixed_operand_types()
{
    CHECK(morfo::mod_pow(2LL, 10, 1000) == 24LL);
    CHECK(morfo::mod_pow(2, 10LL, 1000) == 24);
    CHECK(morfo::mod_pow(2, 10U, 1000ULL) == 24ULL);
    CHECK(morfo::mod_pow(static_cast<short>(2), static_cast<unsigned char>(10), 1000) == 24);
    // A negative base reduced before the common type is taken: -2 is 3 modulo 5, also in unsigned.
    CHECK(morfo::mod_pow(-2, 1, 5U) == 3U);
    CHECK(morfo::mod_pow(-2LL, 3U, static_cast<unsigned char>(5)) == 2LL);
}

} // namespace

int main()
{
    for_each_type<signed char, unsigned char, char, short, unsigned short, int, unsigned, long, unsigned long,
                  long long, unsigned long long, char8_t, char16_t, char32_t, wchar_t>(
        []<class T>() { integer_arm<T>(); });
    for_each_type<signed char, unsigned char, char, short, unsigned short, int, unsigned, long, unsigned long,
                  long long, unsigned long long>([]<class B>() {
        for_each_type<signed char, unsigned char, char, short, unsigned short, int, unsigned, long, unsigned long,
                      long long, unsigned long long>([]<class M>() { mod_pow_base_and_mod<B, M>(); });
    });
    for_each_type<signed char, unsigned char, char, short, unsigned short, int, unsigned, long, unsigned long,
                  long long, unsigned long long, char8_t, char16_t, char32_t, wchar_t>(
        []<class E>() { mod_pow_exponent<E>(); });
    float_arms();
    char_range_shapes();
    views_of_generated_values();
    mixed_operand_types();
    return morfo_test::report();
}
