// What a numeric token may be (docs/modules/io-input.md): for an integer an
// optional sign and decimal digits, and no '-' for an unsigned type; for a
// floating-point type decimal digits with an optional fraction and exponent,
// or inf, infinity or nan in any case. Left to `is >> x` the answer depended
// on the standard library: "0x10" as a double was 16 under libc++ and an error
// under libstdc++, neither read "inf" or "nan", "-1" as an unsigned was
// 4294967295, and "1e-400" was an error under one library and 0 under the other.
import std;
import morfo;

#include "morfo_test.hpp"

namespace
{
// The token through read<T>() and through readln, which parse apart.
template<class T>
std::optional<T> scalar(std::string_view token)
{
    std::istringstream is{std::string{token}};
    try
    {
        return morfo::read<T>(is);
    }
    catch (const std::runtime_error&)
    {
        return std::nullopt;
    }
}

template<class T>
std::optional<T> on_a_line(std::string_view token)
{
    std::istringstream is{std::string{token} + "\n"};
    try
    {
        const auto values = morfo::readln<std::vector<T>>(is);
        return values.size() == 1 ? std::optional<T>{values.front()} : std::nullopt;
    }
    catch (const std::runtime_error&)
    {
        return std::nullopt;
    }
}

template<class T>
bool same(std::optional<T> got, T expected)
{
    if (!got)
        return false;
    if constexpr (std::floating_point<T>)
        return (std::isnan(*got) && std::isnan(expected)) ||
               (*got == expected && std::signbit(*got) == std::signbit(expected));
    else
        return *got == expected;
}

template<class T>
bool reads(std::string_view token, T expected)
{
    return same(scalar<T>(token), expected) && same(on_a_line<T>(token), expected);
}

template<class T>
bool refuses(std::string_view token)
{
    return !scalar<T>(token) && !on_a_line<T>(token);
}

template<std::floating_point T>
void a_floating_point_token_is_decimal()
{
    for (const auto& [token, value] : std::initializer_list<std::pair<std::string_view, T>>{
             {"1.5", T(1.5)}, {"+1.5", T(1.5)}, {"-1.5", T(-1.5)}, {".5", T(0.5)}, {"5.", T(5)}, {"5", T(5)},
             {"1e3", T(1000)}, {"1E+3", T(1000)}, {"+.5e-1", T(0.05L)}, {"010.50", T(10.5)}, {"1e-2", T(0.01L)},
             {"-0", -T(0)}, {"0e999999999999999999999", T(0)}})
        CHECK(reads<T>(token, value));

    for (const std::string_view token : {"0x10", "0x1p3", "1p3", "1e", "1e+", "e5", ".", "+", "-", "+.", "1_000.5",
                                         "1,5", "1.5f", "1d", "1.5abc", "1.5.2", "--1", "+-1", "١.٥"})
        CHECK(refuses<T>(token));

    const T infinity = std::numeric_limits<T>::infinity();
    for (const std::string_view token : {"inf", "Infinity", "+Inf", "INF", "infinity", "+INFINITY"})
        CHECK(reads<T>(token, infinity));
    for (const std::string_view token : {"-inf", "-Infinity", "-INF"})
        CHECK(reads<T>(token, -infinity));
    for (const std::string_view token : {"nan", "NaN", "NAN", "+nan", "-nan"})
        CHECK(scalar<T>(token) && std::isnan(*scalar<T>(token)) && on_a_line<T>(token) &&
              std::isnan(*on_a_line<T>(token)));
    // The words and nothing around them: strtod and from_chars take "nan(chars)".
    for (const std::string_view token : {"nan(abc)", "nan()", "nanx", "na", "in", "infinit", "infinityx", "i", "n",
                                         "++inf", "inf.", "1inf"})
        CHECK(refuses<T>(token));

    // A number past the largest value is out of range, as an integer is; one
    // under the smallest rounds to zero.
    CHECK(refuses<T>("1e5000"));
    CHECK(refuses<T>("-1e5000"));
    CHECK(reads<T>("1e-5000", T(0)));
    CHECK(reads<T>("-1e-5000", -T(0)));
    CHECK(refuses<T>("1e99999999999999999999"));
    CHECK(reads<T>("1e-99999999999999999999", T(0)));
    CHECK(refuses<T>("0.00001e5005"));
    CHECK(reads<T>("100000e-5005", T(0)));
}
} // namespace

int main()
{
    // An integer: a sign and decimal digits.
    for (const auto& [token, value] : std::initializer_list<std::pair<std::string_view, int>>{
             {"10", 10}, {"+5", 5}, {"-5", -5}, {"-0", 0}, {"010", 10}, {"08", 8},
             {"2147483647", 2147483647}, {"-2147483648", std::numeric_limits<int>::min()}})
        CHECK(reads<int>(token, value));
    for (const std::string_view token : {"0x10", "0b11", "0o17", "1_000", "1e3", "12abc", "5.0", "--5", "+-5", "+",
                                         "-", "1,5", "2147483648", "-2147483649", "٣"})
        CHECK(refuses<int>(token));

    CHECK(reads<long long>("9223372036854775807", std::numeric_limits<long long>::max()));
    CHECK(reads<long long>("-9223372036854775808", std::numeric_limits<long long>::min()));
    CHECK(refuses<long long>("9223372036854775808"));
    CHECK(reads<short>("-32768", std::numeric_limits<short>::min()));
    CHECK(refuses<short>("32768"));

    // An unsigned type takes no '-': "-1" was read as 4294967295.
    CHECK(reads<unsigned>("4294967295", 4294967295u));
    CHECK(reads<unsigned>("+5", 5u));
    CHECK(refuses<unsigned>("-1"));
    CHECK(refuses<unsigned>("-0"));
    CHECK(refuses<unsigned>("4294967296"));
    CHECK(reads<std::size_t>("18446744073709551615", std::numeric_limits<std::size_t>::max()));
    CHECK(refuses<std::size_t>("18446744073709551616"));
    CHECK(refuses<unsigned long long>("-5"));

    a_floating_point_token_is_decimal<float>();
    a_floating_point_token_is_decimal<double>();
    a_floating_point_token_is_decimal<long double>();

    CHECK(refuses<double>("1e400"));
    CHECK(refuses<double>("-1.8e308"));
    CHECK(reads<double>("1e-400", 0.0));
    CHECK(reads<double>("5e-324", std::numeric_limits<double>::denorm_min()));
    CHECK(reads<double>("2e-310", 2e-310));
    CHECK(reads<double>("1.7976931348623157e308", std::numeric_limits<double>::max()));
    CHECK(refuses<float>("1e39"));
    CHECK(reads<float>("1e-46", 0.0F));
    CHECK(reads<float>("1e-45", std::numeric_limits<float>::denorm_min()));
    CHECK(reads<float>("3.4028235e38", std::numeric_limits<float>::max()));

    // What println writes, read reads.
    const std::vector<double> printed{std::numeric_limits<double>::denorm_min(), std::numeric_limits<double>::max(),
                                      std::numeric_limits<double>::min() / 2, 0.1, -0.0,
                                      std::numeric_limits<double>::infinity(),
                                      -std::numeric_limits<double>::infinity(),
                                      std::numeric_limits<double>::quiet_NaN()};
    std::stringstream pipe;
    morfo::println(printed, pipe);
    std::vector<double> back;
    try
    {
        back = morfo::read<std::vector<double>>(printed.size(), pipe);
    }
    catch (const std::runtime_error&)
    {
    }
    CHECK(back.size() == printed.size());
    for (std::size_t i = 0; i < printed.size() && i < back.size(); i++)
        CHECK(same(std::optional<double>{back[i]}, printed[i]));

    // The lazy readln<T>() parses as the eager one does.
    {
        std::istringstream is{"+5 010 inf\n0x10\n"};
        std::vector<double> lazy;
        try
        {
            for (const double value : morfo::readln<double>(is))
                lazy.push_back(value);
        }
        catch (const std::runtime_error&)
        {
        }
        CHECK((lazy == std::vector<double>{5.0, 10.0, std::numeric_limits<double>::infinity()}));
        bool threw = false;
        try
        {
            for (const double value : morfo::readln<double>(is))
                lazy.push_back(value);
        }
        catch (const std::runtime_error&)
        {
            threw = true;
        }
        CHECK(threw);
    }

    // A character and a bool are not numbers of digits: `>>` reads them still.
    CHECK(reads<char>("7", '7'));
    CHECK(reads<bool>("1", true));
    CHECK(reads<std::string>("0x10", std::string{"0x10"}));

    // A caller who set the stream's base or locale asked for that reading,
    // as print obeys a stream whose float format was set.
    {
        std::istringstream hex{"ff 10"};
        hex >> std::hex;
        CHECK(morfo::read<int>(hex) == 255);
        CHECK(morfo::read<int>(hex) == 16);
        std::istringstream any{"0x10 010"};
        any.unsetf(std::ios_base::basefield);
        CHECK(morfo::read<int>(any) == 16);
        CHECK(morfo::read<int>(any) == 8);
    }

    // After a refused token the next one is read.
    {
        std::istringstream is{"0x10 7"};
        bool threw = false;
        try
        {
            (void)morfo::read<int>(is);
        }
        catch (const std::runtime_error&)
        {
            threw = true;
        }
        CHECK(threw);
        is.clear();
        std::string rest;
        std::getline(is, rest);
        CHECK(rest.ends_with("7"));
    }

    return morfo_test::report();
}
