// The limits of each type: sum, gcd, lcm, sign and mod_pow at the edges of
// every width, against references written apart from the library. Signed
// overflow in a sum is undefined behaviour and is left to the sanitizer build;
// everything checked here is defined.
import std;
import morfo;

#include "test_support.hpp"

using support::for_each_type;
using support::once;

namespace {

__extension__ using u128 = unsigned __int128;
__extension__ using s128 = __int128;

template<class T>
inline constexpr T low = std::numeric_limits<T>::min();
template<class T>
inline constexpr T high = std::numeric_limits<T>::max();
template<class T>
inline constexpr unsigned width = sizeof(T) * 8;

template<class T>
u128 magnitude(T value)
{
    return value < T{0} ? static_cast<u128>(-static_cast<s128>(value)) : static_cast<u128>(value);
}

u128 ref_gcd(u128 a, u128 b)
{
    while (b != 0) {
        const u128 r = a % b;
        a = b;
        b = r;
    }
    return a;
}

// The largest magnitude is the signed minimum, which has no positive form and keeps its value.
template<class T>
T ref_gcd_of(T a, T b)
{
    const u128 g = ref_gcd(magnitude(a), magnitude(b));
    if constexpr (std::is_signed_v<T>) {
        if (g == (u128{1} << (width<T> - 1))) {
            return low<T>;
        }
    }
    return static_cast<T>(g);
}

// The true lcm's magnitude, wrapped to the width, then made non-negative except for the minimum.
template<class T>
T ref_lcm_of(T a, T b)
{
    if (a == T{0} || b == T{0}) {
        return T{0};
    }
    const u128 g = ref_gcd(magnitude(a), magnitude(b));
    const u128 m = magnitude(a) / g * magnitude(b);
    T v = static_cast<T>(m);
    if constexpr (std::is_signed_v<T>) {
        if (v < T{0} && v != low<T>) {
            v = static_cast<T>(-v);
        }
    }
    return v;
}

template<class T>
void integer_sums_near_the_limits()
{
    using V = std::vector<T>;
    CHECK(morfo::sum(V{high<T>}) == high<T>);
    CHECK(morfo::sum(V{low<T>}) == low<T>);
    CHECK(morfo::sum(V{static_cast<T>(high<T> - T{1}), T{1}}) == high<T>);
    CHECK(morfo::sum(V{high<T>, T{0}, T{0}}) == high<T>);
    if constexpr (std::is_signed_v<T>) {
        CHECK(morfo::sum(V{low<T>, high<T>}) == T{-1});
        CHECK(morfo::sum(V{static_cast<T>(low<T> + T{1}), T{-1}}) == low<T>);
        CHECK(morfo::sum(V{high<T>, low<T>, T{1}}) == T{0});
    } else {
        // Unsigned arithmetic wraps, which the language defines.
        CHECK(morfo::sum(V{high<T>, T{1}}) == T{0});
        CHECK(morfo::sum(V{high<T>, high<T>}) == static_cast<T>(high<T> - T{1}));
    }
}

template<class T>
void signs_at_the_limits()
{
    CHECK(morfo::sign(high<T>) == 1);
    if constexpr (std::is_signed_v<T>) {
        CHECK(morfo::sign(low<T>) == -1);
    } else {
        CHECK(morfo::sign(low<T>) == 0);
    }
}

void float_edges()
{
    using F = std::numeric_limits<float>;
    using D = std::numeric_limits<double>;
    const double inf = D::infinity();
    const double max = D::max();
    const double nan = D::quiet_NaN();
    const float inff = F::infinity();
    const float maxf = F::max();

    // A total past the range is an infinity, even if later values would bring it back.
    CHECK(morfo::sum(std::vector<double>{max, max}) == inf);
    CHECK(morfo::sum(std::vector<double>{max, max, -max}) == inf);
    CHECK(morfo::sum(std::vector<double>{-max, -max}) == -inf);
    CHECK(morfo::sum(std::vector<float>{maxf, maxf}) == inff);
    CHECK(morfo::sum(std::vector<float>{-maxf, -maxf}) == -inff);

    // An infinity or a NaN among the values gives what a plain loop gives.
    CHECK(morfo::sum(std::vector<double>{inf}) == inf);
    CHECK(morfo::sum(std::vector<double>{inf, 1.0}) == inf);
    CHECK(morfo::sum(std::vector<double>{1.0, inf, -max}) == inf);
    CHECK(morfo::sum(std::vector<double>{-inf, -inf}) == -inf);
    CHECK(std::isnan(morfo::sum(std::vector<double>{inf, -inf})));
    CHECK(std::isnan(morfo::sum(std::vector<double>{1.0, nan, 2.0})));
    CHECK(std::isnan(morfo::sum(std::vector<double>{nan})));
    CHECK(std::isnan(morfo::sum(std::vector<double>{inf, nan})));
    CHECK(morfo::sum(std::vector<float>{inff, 1.0F}) == inff);
    CHECK(std::isnan(morfo::sum(std::vector<float>{inff, -inff})));
    CHECK(std::isnan(morfo::sum(std::vector<float>{F::quiet_NaN(), 1.0F})));

    CHECK(morfo::sum(std::vector<double>{max}) == max);
    CHECK(morfo::sum(std::vector<double>{max, -max, 1.0}) == 1.0);
    CHECK(morfo::sum(std::vector<double>{D::denorm_min(), D::denorm_min()}) == D::denorm_min() * 2);
    CHECK(morfo::sum(std::vector<double>{D::min(), -D::min()}) == 0.0);
    CHECK(morfo::sum(std::vector<float>{F::denorm_min()}) == F::denorm_min());

    // float through double: what is left below the double keeps a tie from going the wrong way.
    const float one_up = 0x1.000002p0F;
    CHECK(morfo::sum(std::vector<float>{1.0F, 0x1p-24F, 0x1p-60F}) == one_up);
    CHECK(morfo::sum(std::vector<float>{1.0F, 0x1p-24F, -0x1p-60F}) == 1.0F);
    CHECK(morfo::sum(std::vector<float>{-1.0F, -0x1p-24F, -0x1p-60F}) == -one_up);
    CHECK(morfo::sum(std::vector<float>{-1.0F, -0x1p-24F, 0x1p-60F}) == -1.0F);
    // A plain float loop drops each small term on its own; the true sum keeps them.
    CHECK(morfo::sum(std::vector<float>{1.0F, 0x1p-24F, 0x1p-24F}) == one_up);

    // Exact for double as well: a loop gives 0, the expansion gives the 1.
    CHECK(morfo::sum(std::vector<double>{1e308, 1.0, -1e308}) == 1.0);
    CHECK(morfo::sum(std::vector<double>{1.0, 1e100, 1.0, -1e100}) == 2.0);
}

template<class T>
void signed_minimum()
{
    const T min = low<T>;
    using V = std::vector<T>;
    CHECK(morfo::gcd(V{min}) == min);
    CHECK(morfo::gcd(V{min, min}) == min);
    CHECK(morfo::gcd(V{min, T{0}}) == min);
    CHECK(morfo::gcd(V{T{0}, min}) == min);
    CHECK(morfo::gcd(V{min, T{-1}}) == T{1});
    CHECK(morfo::gcd(V{T{-1}, min}) == T{1});
    CHECK(morfo::gcd(V{min, T{1}}) == T{1});
    CHECK(morfo::gcd(V{min, T{2}}) == T{2});
    CHECK(morfo::gcd(V{T{2}, min}) == T{2});
    CHECK(morfo::gcd(V{min, high<T>}) == T{1});
    CHECK(morfo::gcd(V{T{0}, T{0}}) == T{0});
    CHECK(morfo::gcd(V{T{-4}, T{-6}}) == T{2});
    CHECK(morfo::gcd(V{high<T>, high<T>}) == high<T>);

    CHECK(morfo::lcm(V{min}) == min);
    CHECK(morfo::lcm(V{min, T{1}}) == min);
    CHECK(morfo::lcm(V{T{1}, min}) == min);
    CHECK(morfo::lcm(V{min, T{-1}}) == min);
    CHECK(morfo::lcm(V{min, min}) == min);
    CHECK(morfo::lcm(V{min, T{2}}) == min);
    CHECK(morfo::lcm(V{min, T{0}}) == T{0});
    CHECK(morfo::lcm(V{T{0}, min}) == T{0});
    CHECK(morfo::lcm(V{T{-4}, T{-6}}) == T{12});
    CHECK(morfo::lcm(V{high<T>, high<T>}) == high<T>);
    CHECK(morfo::lcm(V{high<T>, T{1}}) == high<T>);
}

template<class T>
void every_pair_of_an_eight_bit_type()
{
    int wrong_gcd = 0;
    int wrong_lcm = 0;
    for (int ai = low<T>; ai <= high<T>; ++ai) {
        for (int bi = low<T>; bi <= high<T>; ++bi) {
            const T a = static_cast<T>(ai);
            const T b = static_cast<T>(bi);
            const std::array<T, 2> pair{a, b};
            if (morfo::gcd(pair) != ref_gcd_of(a, b)) {
                ++wrong_gcd;
            }
            if (morfo::lcm(pair) != ref_lcm_of(a, b)) {
                ++wrong_lcm;
            }
        }
    }
    CHECK(wrong_gcd == 0);
    CHECK(wrong_lcm == 0);
}

template<class T>
void seeded_against_the_reference()
{
    const unsigned seed = 20261109U + static_cast<unsigned>(sizeof(T));
    std::mt19937_64 gen{seed};
    const auto draw = [&gen]() {
        switch (gen() % 8) {
        case 0:
            return low<T>;
        case 1:
            return high<T>;
        case 2:
            return T{0};
        case 3:
            return static_cast<T>(gen() % 13);
        default:
            return static_cast<T>(gen());
        }
    };
    int mistakes = 0;
    for (int round = 0; round < 20000; ++round) {
        const T a = draw();
        const T b = draw();
        const T c = draw();
        const std::vector<T> values{a, b, c};
        const T expected_gcd = ref_gcd_of(ref_gcd_of(a, b), c);
        // gcd stops at 1 and lcm folds pairs: the left fold is the answer either way.
        const T expected_lcm = ref_lcm_of(ref_lcm_of(T{1}, a), b);
        const T expected_lcm_3 = ref_lcm_of(expected_lcm, c);
        if (morfo::gcd(values) != expected_gcd || morfo::lcm(values) != expected_lcm_3) {
            ++mistakes;
            std::println(std::cerr, "seed {} round {}", seed, round);
        }
    }
    CHECK(mistakes == 0);
}

void mod_pow_at_the_top()
{
    // The expected values are Python's pow(base, exp, mod); near 2^64 only a 128-bit product gets them.
    using ull = unsigned long long;
    CHECK(morfo::mod_pow(18446744073709551614ULL, 18446744073709551613ULL, 18446744073709551557ULL)
          == 7949354809793827902ULL);
    CHECK(morfo::mod_pow(18446744073709551615ULL, 3ULL, 18446744073709551615ULL) == 0ULL);
    CHECK(morfo::mod_pow(18446744073709551614ULL, 3ULL, 18446744073709551615ULL) == 18446744073709551614ULL);
    CHECK(morfo::mod_pow(123456789012345ULL, 18446744073709551615ULL, 18446744073709551615ULL)
          == 17665962100424787030ULL);
    CHECK(morfo::mod_pow(ull{3}, ull{1} << 63, ull{1} << 63) == 1ULL);

    using ll = long long;
    CHECK(morfo::mod_pow(9223372036854775806LL, 9223372036854775805LL, 9223372036854775807LL) == 9223372036854775806LL);
    CHECK(morfo::mod_pow(ll{-1}, ll{2}, high<ll>) == 1LL);
    CHECK(morfo::mod_pow(low<ll>, ll{3}, high<ll>) == 9223372036854775806LL);
    CHECK(morfo::mod_pow(high<ll>, high<ll>, 9223372036854775783LL) == 86762353606963200LL);

    CHECK(morfo::mod_pow(4294967295U, 4294967295U, 4294967295U) == 0U);
    CHECK(morfo::mod_pow(4294967294U, 4294967295U, 4294967291U) == 243U);

    CHECK(morfo::mod_pow(high<int>, high<int>, high<int>) == 0);
    CHECK(morfo::mod_pow(low<int>, 3, high<int>) == 2147483646);
    CHECK(morfo::mod_pow(-1, high<int>, high<int>) == 2147483646);

    CHECK(morfo::mod_pow(high<short>, high<short>, short{32749}) == short{83});
    CHECK(morfo::mod_pow(low<short>, short{3}, high<short>) == short{32766});
    CHECK(morfo::mod_pow(high<signed char>, high<signed char>, high<signed char>) == static_cast<signed char>(0));
    CHECK(morfo::mod_pow(low<signed char>, static_cast<signed char>(3), high<signed char>) == static_cast<signed char>(126));
    CHECK(morfo::mod_pow(static_cast<unsigned char>(254), static_cast<unsigned char>(255), static_cast<unsigned char>(251))
          == static_cast<unsigned char>(243));
}

template<class T>
void mod_of_one_is_always_zero()
{
    CHECK(morfo::mod_pow(T{0}, T{0}, T{1}) == T{0});
    CHECK(morfo::mod_pow(T{1}, T{0}, T{1}) == T{0});
    CHECK(morfo::mod_pow(high<T>, high<T>, T{1}) == T{0});
    if constexpr (std::is_signed_v<T>) {
        CHECK(morfo::mod_pow(low<T>, T{2}, T{1}) == T{0});
    }
    CHECK(morfo::mod_pow(T{0}, T{0}, high<T>) == T{1});
    CHECK(morfo::mod_pow(T{0}, T{3}, high<T>) == T{0});
}

void gcd_stops_reading_at_one()
{
    // Only a single-pass source can show it: the rest is left unread.
    auto stops = once<int>({6, 9, 2, 7, 8});
    CHECK(morfo::gcd(stops) == 1);
    CHECK(stops.position() == 2);

    auto stops_immediately = once<int>({1, 99});
    CHECK(morfo::gcd(stops_immediately) == 1);
    CHECK(stops_immediately.position() == 0);

    auto all_read = once<int>({6, 9, 12});
    CHECK(morfo::gcd(all_read) == 3);
    CHECK(all_read.position() == 3);

    auto negative_one = once<int>({-1, 99});
    CHECK(morfo::gcd(negative_one) == 1);
    CHECK(negative_one.position() == 0);

    std::vector<int> a_view_source{4, 3, 99, 99};
    int reads = 0;
    auto counted = a_view_source | std::views::transform([&reads](int x) {
        ++reads;
        return x;
    });
    CHECK(morfo::gcd(counted) == 1);
    CHECK(reads == 2);

    std::istringstream stream{"6 9 2 5"};
    auto tokens = std::views::istream<int>(stream);
    CHECK(morfo::gcd(tokens) == 1);
    int remaining = 0;
    stream >> remaining;
    CHECK(remaining == 5);
}

} // namespace

int main()
{
    for_each_type<signed char, unsigned char, char, short, unsigned short, int, unsigned, long, unsigned long,
                  long long, unsigned long long>([]<class T>() {
        integer_sums_near_the_limits<T>();
        signs_at_the_limits<T>();
    });
    for_each_type<char8_t, char16_t, char32_t, wchar_t>([]<class T>() { signs_at_the_limits<T>(); });
    float_edges();
    for_each_type<signed char, short, int, long, long long>([]<class T>() { signed_minimum<T>(); });
    for_each_type<signed char, unsigned char, char>([]<class T>() { every_pair_of_an_eight_bit_type<T>(); });
    for_each_type<short, unsigned short, int, unsigned, long, unsigned long, long long, unsigned long long>(
        []<class T>() { seeded_against_the_reference<T>(); });
    mod_pow_at_the_top();
    for_each_type<signed char, unsigned char, short, unsigned short, int, unsigned, long, unsigned long, long long,
                  unsigned long long>([]<class T>() { mod_of_one_is_always_zero<T>(); });
    gcd_stops_reading_at_one();
    return morfo_test::report();
}
