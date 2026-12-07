// A floating-point element is written as the shortest decimal text that
// reads back as the same value, with no exponent (docs/modules/io-output.md).
// A stream left to itself writes six significant digits, so 1234567.0 came
// out as 1.23457e+06: another number. A caller who has set the stream's own
// float format is still obeyed.
import std;
import morfo;

#include "morfo_test.hpp"

namespace
{
template<class R>
std::string printed(R&& range)
{
    std::ostringstream os;
    morfo::print(std::forward<R>(range), " ", os);
    return os.str();
}

template<class R>
std::string printed_ln(R&& range)
{
    std::ostringstream os;
    morfo::println(std::forward<R>(range), os);
    return os.str();
}

// What morfo::print wrote for `value` reads back as `value`, bit for bit,
// and holds neither an exponent nor more than the one line.
template<std::floating_point T>
bool reads_back(T value)
{
    std::string text = printed(std::vector<T>{value});
    if (text.empty() || text.back() != '\n')
        return false;
    text.pop_back();
    if (text.find_first_of("eE \n") != std::string::npos)
        return false;
    // strtold and its siblings: libc++ has no std::from_chars for long double.
    char* end{};
    T parsed{};
    if constexpr (std::same_as<T, float>)
        parsed = std::strtof(text.c_str(), &end);
    else if constexpr (std::same_as<T, double>)
        parsed = std::strtod(text.c_str(), &end);
    else
        parsed = std::strtold(text.c_str(), &end);
    return end == text.c_str() + text.size() && parsed == value && std::signbit(parsed) == std::signbit(value);
}

template<std::floating_point T>
void every_edge_reads_back()
{
    using limits = std::numeric_limits<T>;
    for (const T value : {limits::max(), limits::lowest(), limits::min(), limits::denorm_min(), limits::epsilon(),
                          std::nextafter(limits::min(), T{0}), std::nextafter(T{1}, T{2}), T{0}, -T{0}})
    {
        CHECK(reads_back(value));
        CHECK(reads_back(-value));
    }
}
} // namespace

int main()
{
    // The two of the review: six significant digits lost both.
    CHECK(printed(std::vector<double>{1234567.0, 123456789.125}) == "1234567 123456789.125\n");
    CHECK(printed_ln(std::vector<double>{1234567.0, 123456789.125}) == "1234567\n123456789.125\n");

    // The shortest text that reads back, not seventeen digits.
    CHECK(printed(std::vector<double>{0.1, 0.1 + 0.2, 1.0 / 3.0}) == "0.1 0.30000000000000004 0.3333333333333333\n");
    CHECK(printed(std::vector<double>{1.5, 2.0, -3.0, 100.0}) == "1.5 2 -3 100\n");
    CHECK(printed(std::vector<float>{0.1F, 16777216.0F, 2.5e-5F}) == "0.1 16777216 0.000025\n");
    CHECK(printed(std::vector<long double>{0.5L, 1234567.0L}) == "0.5 1234567\n");

    // No exponent at either end.
    CHECK(printed(std::vector<double>{1e21, 1e-7, 1e22}) == "1000000000000000000000 0.0000001 10000000000000000000000\n");

    // Past 2^53 a double is an integer, and its own digits are the shortest
    // text there is for it: 1e23 is not a double, the one nearest to it is.
    CHECK(printed(std::vector<double>{1e23, 123456789012345680000.0}) ==
          "99999999999999991611392 123456789012345683968\n");
    CHECK(printed(std::vector<float>{3.4028235e38F}) == "340282346638528859811704183484516925440\n");

    // The values that are not numbers of digits.
    CHECK(printed(std::vector<double>{-0.0, std::numeric_limits<double>::infinity(),
                                      -std::numeric_limits<double>::infinity()}) == "-0 inf -inf\n");
    CHECK(printed(std::vector<double>{std::numeric_limits<double>::quiet_NaN()}) == "nan\n");

    // A view of floating-point values, and one that yields them by value.
    const std::vector<int> halves{1, 2, 3};
    CHECK(printed(halves | std::views::transform([](int x) { return x / 2.0; })) == "0.5 1 1.5\n");

    every_edge_reads_back<float>();
    every_edge_reads_back<double>();
    every_edge_reads_back<long double>();

    std::mt19937_64 engine{20261205};
    for (int round = 0; round < 20000; round++)
    {
        const double value = std::bit_cast<double>(engine());
        if (std::isfinite(value))
            CHECK(reads_back(value));
        const float narrow = std::bit_cast<float>(static_cast<std::uint32_t>(engine()));
        if (std::isfinite(narrow))
            CHECK(reads_back(narrow));
    }

    // A long double keeps its own digits where it is wider than a double.
    // libc++'s to_chars writes it through double, and on Linux that printed
    // the nearest double, and "inf" past the largest one.
    for (int round = 0; round < 2000; round++)
    {
        const long double wide = std::ldexp(static_cast<long double>(engine()) / 3.0L,
                                            static_cast<int>(engine() % 400) - 200);
        CHECK(reads_back(wide));
        CHECK(reads_back(-wide));
    }
    CHECK(printed(std::vector<long double>{0.1L, 1e15L, -2.5e-7L}) == "0.1 1000000000000000 -0.00000025\n");
    CHECK(printed(std::vector<long double>{std::ldexp(1.0L, 100), -std::ldexp(1.0L, 200)}) ==
          "1267650600228229401496703205376 -1606938044258990275541962092341162602522202993782792835301376\n");

    // A caller who set the stream's float format asked for that one.
    const std::vector<double> thirds{1.0 / 3.0, 2.0};
    std::ostringstream fixed;
    fixed << std::fixed << std::setprecision(2);
    morfo::print(thirds, " ", fixed);
    CHECK(fixed.str() == "0.33 2.00\n");

    std::ostringstream digits;
    digits << std::setprecision(3);
    morfo::println(thirds, digits);
    CHECK(digits.str() == "0.333\n2\n");

    std::ostringstream scientific;
    scientific << std::scientific << std::setprecision(1);
    morfo::print(thirds, " ", scientific);
    CHECK(scientific.str() == "3.3e-01 2.0e+00\n");

    std::ostringstream sign;
    sign << std::showpos;
    morfo::print(thirds, " ", sign);
    CHECK(sign.str() == "+0.333333 +2\n");

    // The width a caller set is spent on the first element, as `os << x`
    // spends it.
    std::ostringstream wide;
    wide << std::setw(6);
    morfo::print(std::vector<double>{1.5, 2.5}, " ", wide);
    CHECK(wide.str() == "   1.5 2.5\n");

    return morfo_test::report();
}
