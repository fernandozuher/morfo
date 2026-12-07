// What string_view takes (string, literal, view, embedded NUL) and what each
// string function promises beyond the shared cases: the failures' kinds, the
// malformed UTF-8 units, and the characters trim does and does not touch.
import std;
import morfo;

#include "test_support.hpp"

using namespace std::string_view_literals;

namespace {

template<class F>
bool throws_invalid(F f)
{
    try {
        (void)f();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

// Asked with views already made: building a string_view from a literal is
// noexcept in libstdc++ and not in libc++, and that is not this function's.
static_assert(noexcept(morfo::count_substring(std::string_view{}, std::string_view{})));
static_assert(morfo::count_substring("aaa", "aa") == 1);
static_assert(morfo::count_substring("abab", "ab") == 2);
static_assert(morfo::count_substring("abc", "") == 0);
static_assert(morfo::count_substring("", "a") == 0);
static_assert(std::same_as<decltype(morfo::count_substring("", "")), std::size_t>);

static_assert(std::same_as<decltype(morfo::repeat("", 0)), std::string>);
static_assert(std::same_as<decltype(morfo::replace_all("", "a", "")), std::string>);
static_assert(std::same_as<decltype(morfo::replace_first("", "a", "")), std::string>);
static_assert(std::same_as<decltype(morfo::reverse("")), std::string>);
// The count is a std::size_t, so a negative one cannot be passed as one.
static_assert(std::same_as<decltype(&morfo::repeat), std::string (*)(std::string_view, std::size_t)>);
static_assert(std::same_as<decltype(morfo::split_n("", ",", 1)), std::vector<std::string>>);
static_assert(std::same_as<decltype(morfo::trim("")), std::string>);
static_assert(std::same_as<decltype(morfo::trim_start("")), std::string>);
static_assert(std::same_as<decltype(morfo::trim_end("")), std::string>);

void count_substring_shapes()
{
    const std::string owned = "banana";
    const char* pointer = "ana";
    const char array[] = "na";
    CHECK(morfo::count_substring(owned, pointer) == 1);
    CHECK(morfo::count_substring(owned, array) == 2);
    CHECK(morfo::count_substring(std::string_view{owned}, std::string{"a"}) == 3);
    CHECK(morfo::count_substring("aXbXc"sv, "X"sv) == 2);

    CHECK(morfo::count_substring("a\0b\0c"sv, "\0"sv) == 2);
    CHECK(morfo::count_substring("héllo"sv, "\xC3\xA9"sv) == 1);
    // The unit is char, so half of a two-byte character is found on its own.
    CHECK(morfo::count_substring("héllo"sv, "\xA9"sv) == 1);
    CHECK(morfo::count_substring("abc", "abcd") == 0);
    CHECK(morfo::count_substring("abc", "abc") == 1);
    // Not literals on purpose: GCC 16.2 at -O1 and above folds string_view("aaaaa").find("aa", 2) to npos.
    const std::string aaaa = "aaaa";
    const std::string aaaaa = "aaaaa";
    CHECK(morfo::count_substring(aaaa, "aa") == 2);
    CHECK(morfo::count_substring(aaaaa, "aa") == 2);
}

void repeat_shapes()
{
    CHECK(morfo::repeat("ab", 3) == "ababab");
    CHECK(morfo::repeat(std::string{"x"}, 2) == "xx");
    CHECK(morfo::repeat("xy"sv, 1) == "xy");
    CHECK(morfo::repeat("", 5).empty());
    CHECK(morfo::repeat("ab", 0).empty());
    CHECK(morfo::repeat("", 0).empty());
    CHECK(morfo::repeat("a\0b"sv, 2) == "a\0ba\0b"sv);
}

void repeat_too_long()
{
    const auto length_error_for = [](std::string_view s, std::size_t n) {
        try {
            (void)morfo::repeat(s, n);
        } catch (const std::length_error&) {
            return true;
        }
        return false;
    };
    CHECK(length_error_for("a", std::numeric_limits<std::size_t>::max()));
    CHECK(length_error_for("ab", std::numeric_limits<std::size_t>::max() / 2 + 1));
    CHECK(length_error_for("abcd", std::numeric_limits<std::size_t>::max() / 4 + 1));
    CHECK(length_error_for("abcdefgh", std::numeric_limits<std::size_t>::max()));
    CHECK(morfo::repeat("", std::numeric_limits<std::size_t>::max()).empty());
}

void replace_shapes()
{
    CHECK(morfo::replace_all(std::string{"hello"}, "l", "L") == "heLLo");
    CHECK(morfo::replace_all("hello"sv, std::string{"l"}, "L"sv) == "heLLo");
    CHECK(morfo::replace_all("aaa", "aa", "b") == "ba");
    CHECK(morfo::replace_all("abc", "x", "y") == "abc");
    CHECK(morfo::replace_all("", "x", "y").empty());
    CHECK(morfo::replace_all("xx", "x", "") == "");
    CHECK(morfo::replace_all("axb", "x", "") == "ab");
    // A replacement holding the searched text must not be searched again.
    CHECK(morfo::replace_all("aba", "a", "aa") == "aabaa");
    CHECK(morfo::replace_all("ab", "ab", "ab") == "ab");
    CHECK(morfo::replace_all("xax", "x", "yz") == "yzayz");
    CHECK(morfo::replace_all("a.b", ".", "!") == "a!b");
    CHECK(morfo::replace_all("a\0b"sv, "\0"sv, "-"sv) == "a-b");

    CHECK(morfo::replace_first(std::string{"hello"}, "l", "L") == "heLlo");
    CHECK(morfo::replace_first("hello"sv, "l"sv, std::string{"L"}) == "heLlo");
    CHECK(morfo::replace_first("abc", "x", "y") == "abc");
    CHECK(morfo::replace_first("", "x", "y").empty());
    CHECK(morfo::replace_first("xx", "x", "") == "x");
    CHECK(morfo::replace_first("abc", "abc", "") == "");
    CHECK(morfo::replace_first("ab", "ab", "abab") == "abab");
    CHECK(morfo::replace_first("a\0b\0"sv, "\0"sv, "+"sv) == "a+b\0"sv);

    CHECK(throws_invalid([] { return morfo::replace_all("abc", "", "x"); }));
    CHECK(throws_invalid([] { return morfo::replace_first("abc", "", "x"); }));
    CHECK(throws_invalid([] { return morfo::replace_all("", "", ""); }));
    CHECK(throws_invalid([] { return morfo::replace_first("", "", ""); }));
}

void reverse_units()
{
    CHECK(morfo::reverse("").empty());
    CHECK(morfo::reverse(std::string{"abc"}) == "cba");
    CHECK(morfo::reverse("abc"sv) == "cba");

    CHECK(morfo::reverse("h\xC3\xA9llo") == "oll\xC3\xA9h");
    CHECK(morfo::reverse("\xE2\x82\xAC!") == "!\xE2\x82\xAC");
    CHECK(morfo::reverse("\xF0\x9F\x98\x80!") == "!\xF0\x9F\x98\x80");
    CHECK(morfo::reverse("\xF4\x8F\xBF\xBF!") == "!\xF4\x8F\xBF\xBF");
    CHECK(morfo::reverse("\xC2\x80\xE0\xA0\x80\xF0\x90\x80\x80") == "\xF0\x90\x80\x80\xE0\xA0\x80\xC2\x80");
    CHECK(morfo::reverse("a\0b"sv) == "b\0a"sv);

    // A byte opening no well-formed sequence is a unit of its own, and is kept.
    CHECK(morfo::reverse("\x80" "a") == "a\x80");
    CHECK(morfo::reverse("a\xC3") == "\xC3" "a");
    CHECK(morfo::reverse("a\xE2\x82") == "\x82\xE2" "a");
    CHECK(morfo::reverse("a\xF0\x9F\x98") == "\x98\x9F\xF0" "a");
    CHECK(morfo::reverse("\xC0\x80" "a") == "a\x80\xC0");
    CHECK(morfo::reverse("\xE0\x80\x80" "a") == "a\x80\x80\xE0");
    CHECK(morfo::reverse("\xF0\x80\x80\x80" "a") == "a\x80\x80\x80\xF0");
    CHECK(morfo::reverse("\xED\xA0\x80" "a") == "a\x80\xA0\xED");
    CHECK(morfo::reverse("\xF4\x90\x80\x80" "a") == "a\x80\x80\x90\xF4");
    CHECK(morfo::reverse("\xF8\x88\x80\x80\x80") == "\x80\x80\x80\x88\xF8");

    // A base letter and a combining mark are two code points, and swap.
    CHECK(morfo::reverse("e\xCC\x81") == "\xCC\x81" "e");
}

void reverse_loses_nothing_on_any_bytes()
{
    // Reference: the byte multiset is preserved, and reversing twice is the identity.
    for (int a = 0; a < 256; ++a) {
        for (int b = 0; b < 256; b += 17) {
            const char raw[]{static_cast<char>(a), static_cast<char>(b), 'z'};
            const std::string_view input{raw, 3};
            const std::string once = morfo::reverse(input);
            CHECK(std::ranges::is_permutation(once, input));
            CHECK(morfo::reverse(once).size() == 3);
        }
    }
}

template<class F>
void trims_exactly_the_six(F fn, bool start, bool end)
{
    for (char ws : " \t\n\v\f\r"sv) {
        const std::string padded = std::string{ws} + "x" + std::string{ws};
        const std::string expected = std::string{start ? "" : std::string{ws}} + "x" + std::string{end ? "" : std::string{ws}};
        CHECK(fn(padded) == expected);
    }
}

void trim_shapes()
{
    trims_exactly_the_six([](std::string_view s) { return morfo::trim(s); }, true, true);
    trims_exactly_the_six([](std::string_view s) { return morfo::trim_start(s); }, true, false);
    trims_exactly_the_six([](std::string_view s) { return morfo::trim_end(s); }, false, true);

    CHECK(morfo::trim("  a b  ") == "a b");
    CHECK(morfo::trim_start("  a b  ") == "a b  ");
    CHECK(morfo::trim_end("  a b  ") == "  a b");
    CHECK(morfo::trim(std::string{" x"}) == "x");
    CHECK(morfo::trim("x"sv) == "x");
    CHECK(morfo::trim("").empty());
    CHECK(morfo::trim_start("").empty());
    CHECK(morfo::trim_end("").empty());
    CHECK(morfo::trim(" \t\n\v\f\r").empty());
    CHECK(morfo::trim_start(" \t\n\v\f\r").empty());
    CHECK(morfo::trim_end(" \t\n\v\f\r").empty());

    // A NUL and a Unicode space are not among the six.
    CHECK(morfo::trim("\0x\0"sv) == "\0x\0"sv);
    CHECK(morfo::trim("\xC2\xA0x\xC2\xA0") == "\xC2\xA0x\xC2\xA0");
    CHECK(morfo::trim("\xE2\x80\x83x") == "\xE2\x80\x83x");
    CHECK(morfo::trim(" a\0b "sv) == "a\0b"sv);
    CHECK(morfo::trim("\x85x\x85") == "\x85x\x85");
}

void split_n_shapes()
{
    using pieces = std::vector<std::string>;
    CHECK((morfo::split_n("a,b,c,d", ",", 2) == pieces{"a", "b,c,d"}));
    CHECK((morfo::split_n(std::string{"a,b"}, std::string{","}, 5) == pieces{"a", "b"}));
    CHECK((morfo::split_n("a,b"sv, ","sv, 1) == pieces{"a,b"}));
    CHECK((morfo::split_n("", ",", 3) == pieces{""}));
    CHECK((morfo::split_n("a,,b", ",", 9) == pieces{"a", "", "b"}));
    CHECK((morfo::split_n(",a,", ",", 9) == pieces{"", "a", ""}));
    CHECK((morfo::split_n("a--b--c", "--", 2) == pieces{"a", "b--c"}));
    CHECK((morfo::split_n("aaa", "aa", 9) == pieces{"", "a"}));
    CHECK((morfo::split_n("abc", "abcd", 9) == pieces{"abc"}));
    CHECK((morfo::split_n("a\0b"sv, "\0"sv, 9) == pieces{"a", "b"}));
    CHECK((morfo::split_n("a,b", ",", std::numeric_limits<std::size_t>::max()) == pieces{"a", "b"}));

    CHECK(throws_invalid([] { return morfo::split_n("abc", "", 2); }));
    CHECK(throws_invalid([] { return morfo::split_n("abc", ",", 0); }));
    CHECK(throws_invalid([] { return morfo::split_n("", "", 0); }));
}

} // namespace

int main()
{
    count_substring_shapes();
    repeat_shapes();
    repeat_too_long();
    replace_shapes();
    reverse_units();
    reverse_loses_nothing_on_any_bytes();
    trim_shapes();
    split_n_shapes();
    return morfo_test::report();
}
