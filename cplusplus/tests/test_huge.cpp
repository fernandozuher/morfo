// Enormous counts and exploding sizes. Everything lazy has to stay lazy: each
// of these finishes at once or not at all, and materializing any of them would
// mean out of memory or the end of the universe.
import std;
import morfo;

#include "test_support.hpp"

namespace {

constexpr auto max_size = std::numeric_limits<std::size_t>::max();

void combinatorics_explode_only_if_asked()
{
    const std::vector<int> large(100000, 1);
    auto many = morfo::combinations(large, 3);
    auto a = many.begin();
    CHECK((*a == std::vector<int>{1, 1, 1}));
    ++a;
    CHECK((*a == std::vector<int>{1, 1, 1}));

    // C(200, 100) is near 10^58.
    std::vector<int> hundred_two(200);
    std::iota(hundred_two.begin(), hundred_two.end(), 0);
    auto astronomic = morfo::combinations(hundred_two, 100);
    auto first = *astronomic.begin();
    CHECK(first.size() == 100);
    CHECK(first.front() == 0);
    CHECK(first.back() == 99);

    // 100! orderings, of which only two are made.
    std::vector<int> hundred(100);
    std::iota(hundred.begin(), hundred.end(), 0);
    auto orderings = morfo::permutations(hundred);
    auto o = orderings.begin();
    CHECK(*o == hundred);
    ++o;
    std::vector<int> second = hundred;
    std::ranges::swap(second[98], second[99]);
    CHECK(*o == second);

    // A million positions, a handful of items: the source is read only for the items made.
    int reads = 0;
    auto counted = std::views::iota(0, 1000000) | std::views::transform([&reads](int x) {
        ++reads;
        return x;
    });
    auto lazy = morfo::combinations(counted, 5) | std::views::take(3);
    std::vector<std::vector<int>> taken;
    for (const auto& item : lazy) {
        taken.push_back(item);
    }
    CHECK(taken.size() == 3);
    CHECK(reads == 3 * 5);

    // r past the input is settled without touching anything.
    int untouched = 0;
    auto watched = std::views::iota(0, 10) | std::views::transform([&untouched](int x) {
        ++untouched;
        return x;
    });
    auto nothing = morfo::combinations(watched, 11);
    CHECK(nothing.begin() == std::default_sentinel);
    CHECK(untouched == 0);

    // r == 0 over the largest input is one empty selection, with no work.
    auto one_empty = morfo::combinations(hundred, 0);
    auto e = one_empty.begin();
    CHECK(e != std::default_sentinel);
    CHECK((*e).empty());
    ++e;
    CHECK(e == std::default_sentinel);

    // r as large as the type can say.
    auto too_many = morfo::combinations(hundred, std::numeric_limits<std::ptrdiff_t>::max());
    CHECK(too_many.begin() == std::default_sentinel);
    auto too_many_p = morfo::permutations(hundred, std::numeric_limits<std::ptrdiff_t>::max());
    CHECK(too_many_p.begin() == std::default_sentinel);

    // A generated range of size 2^40 costs no more than its size in an integer.
    auto generated = morfo::combinations(std::views::iota(0LL, 1LL << 40), 2) | std::views::take(1);
    for (const auto& pair : generated) {
        CHECK(pair == std::vector<long long>({0, 1}));
    }
}

void lazy_reads_do_nothing_until_asked()
{
    // A count no input can fill: a lazy view holds it as a number, reading nothing.
    std::istringstream is{"1 2"};
    auto lazy = morfo::read<int>(max_size, is);
    CHECK(std::ranges::size(lazy) == max_size);
    CHECK(is.tellg() == std::streampos{0});
    auto it = lazy.begin();
    CHECK(*it == 1);

    // Counting past the input stops at its end with the input's own error, in time O(input).
    std::istringstream short_skip{"1 2"};
    try {
        morfo::skip_input(max_size, short_skip);
        CHECK(false);
    } catch (const std::runtime_error&) {
        CHECK(true);
    }

    // A set has no reserve, so a count past the input only fails at the end of the input.
    std::istringstream short_set{"1 2"};
    try {
        (void)morfo::read<std::set<int>>(max_size, short_set);
        CHECK(false);
    } catch (const std::runtime_error&) {
        CHECK(true);
    }

    // A vector would reserve first; whatever fails, it fails cleanly and at once.
    std::istringstream short_vector{"1 2"};
    bool threw = false;
    try {
        (void)morfo::read<std::vector<int>>(max_size / 2, short_vector);
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
}

void deep_folds_use_no_recursion()
{
    const std::vector<int> million(1000000, 12);
    CHECK(morfo::gcd(million) == 12);
    CHECK(morfo::lcm(million) == 12);
    CHECK(morfo::sum(million) == 12000000);
    CHECK(morfo::distinct(million).size() == 1);
    CHECK(morfo::counter(million).at(12) == 1000000);
    CHECK(morfo::reduce_many(million, std::plus<>{}, 0L) == std::tuple{12000000L});
}

void long_strings_stay_linear()
{
    const std::string aaa(1 << 20, 'a');
    CHECK(morfo::count_substring(aaa, "aa") == (1 << 19));
    CHECK(morfo::replace_all(aaa, "a", "bb").size() == (1 << 21));
    CHECK(morfo::split_n(aaa, "a", 10).size() == 10);
    CHECK(morfo::reverse(aaa) == aaa);
    CHECK(morfo::trim(aaa) == aaa);
    CHECK(morfo::repeat("ab", 1 << 20).size() == (1 << 21));
}

} // namespace

int main()
{
    combinatorics_explode_only_if_asked();
    lazy_reads_do_nothing_until_asked();
    deep_folds_use_no_recursion();
    long_strings_stay_linear();
    return morfo_test::report();
}
