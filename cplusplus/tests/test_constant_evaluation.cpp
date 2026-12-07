// Every function that is constexpr, called where only a constant will do: a
// static_assert is the test, and the compiler is what runs it. counter,
// distinct and group_by are left out, a hash table being no constant; so are
// the readers and the printers, a stream being none either.
import std;
import morfo;

#include "test_support.hpp"

namespace {

using words = std::vector<std::string>;
using pairs = std::vector<std::pair<int, int>>;

// strings
static_assert(morfo::count_substring("banana", "an") == 2);
static_assert(morfo::repeat("ab", 3) == "ababab");
static_assert(morfo::repeat("ab", 0).empty());
static_assert(morfo::reverse("abc") == "cba");
static_assert(morfo::reverse("h\xc3\xa9") == "\xc3\xa9h");
static_assert(morfo::replace_all("aaa", "a", "b") == "bbb");
static_assert(morfo::replace_first("aaa", "a", "b") == "baa");
static_assert(morfo::split_n("a,b,c", ",", 2) == words{"a", "b,c"});
static_assert(morfo::trim("  a  ") == "a");
static_assert(morfo::trim_start("  a  ") == "a  ");
static_assert(morfo::trim_end("  a  ") == "  a");

// math
static_assert(morfo::gcd(std::array{12, 18, 30}) == 6);
static_assert(morfo::lcm(std::array{4, 6}) == 12);
static_assert(morfo::sum(std::array{1, 2, 3}) == 6);
static_assert(morfo::sum(std::array{0.5, 0.25}) == 0.75);
static_assert(morfo::sum(std::array{1e100, 1.0, -1e100}) == 1.0);
static_assert(morfo::sum(std::array{0.5f, 0.25f}) == 0.75f);
static_assert(morfo::sum(std::array{16777216.0f, 1.0f, 1.0f}) == 16777218.0f);
static_assert(morfo::sign(-3) == -1);
static_assert(morfo::mod_pow(2, 10, 1000) == 24);

// nullish
inline constexpr int fallback = 5;
static_assert(morfo::or_if_falsy(0, 7) == 7);
static_assert(morfo::or_if_falsy(std::string_view{}, std::string_view{"x"}) == "x");
static_assert(morfo::or_if_nullptr(static_cast<const int*>(nullptr), &fallback) == &fallback);
static_assert(morfo::or_if_nullptr(std::optional<int>{}, 5) == 5);
static_assert(morfo::or_if_nullptr(std::optional<int>{}, std::optional<int>{4}) == std::optional<int>{4});
static_assert(morfo::or_if_nullptr(std::optional<int>{}, std::optional<int>{}, std::optional<int>{3})
              == std::optional<int>{3});
static_assert(morfo::or_if_nullptr(2, 9) == 2);

// collections
inline constexpr std::array scores{10, 20, 30};
static_assert(morfo::at(scores, -1) == 30);
static_assert(morfo::zip_longest(std::array{1, 2}, std::array{3}, 0) == pairs{{1, 3}, {2, 0}});
static_assert(morfo::reduce_many(scores, std::plus{}, 0, std::multiplies{}, 1) == std::tuple{60, 6000});
static_assert([] {
    std::vector v{1, 1, 2, 2, 1};
    return morfo::unique(v) == std::vector{1, 2, 1};
}());

// sets: a string_view answers contains(), and is a constant.
static_assert(morfo::is_subset(std::string_view{"ab"}, std::string_view{"abc"}));
static_assert(morfo::is_superset(std::string_view{"abc"}, std::string_view{"ab"}));
static_assert(morfo::is_disjoint(std::string_view{"ab"}, std::string_view{"cd"}));

} // namespace

int main()
{
    CHECK(true);
    return morfo_test::report();
}
