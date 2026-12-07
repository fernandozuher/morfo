// A seed that is itself a pair or tuple is one accumulator and is kept whole,
// even with a single fold, where deduction used to unpack it or copy it.
import std;
import morfo;

#include "test_support.hpp"

namespace {

void reduce_many_seed_is_a_pair_or_tuple()
{
    // A single fold whose accumulator is itself a pair or a tuple: the seed is one accumulator, not unpacked.
    const std::vector<int> v{1, 2, 3};
    const auto paired = morfo::reduce_many(
        v,
        [](std::pair<int, int> acc, int x) { return std::pair{acc.first + x, acc.second + 1}; },
        std::pair{0, 0});
    static_assert(std::same_as<std::remove_const_t<decltype(paired)>, std::tuple<std::pair<int, int>>>);
    CHECK((std::get<0>(paired) == std::pair{6, 3}));

    const auto tupled = morfo::reduce_many(
        v,
        [](std::tuple<int> acc, int x) { return std::tuple{std::get<0>(acc) + x}; },
        std::tuple{0});
    static_assert(std::same_as<std::remove_const_t<decltype(tupled)>, std::tuple<std::tuple<int>>>);
    CHECK((std::get<0>(tupled) == std::tuple{6}));

    const auto two = morfo::reduce_many(
        v,
        [](std::pair<int, int> acc, int x) { return std::pair{acc.first + x, acc.second + 1}; },
        std::pair{0, 0},
        std::plus<>{},
        0);
    CHECK((std::get<0>(two) == std::pair{6, 3}));
    CHECK(std::get<1>(two) == 6);
}

} // namespace

int main()
{
    reduce_many_seed_is_a_pair_or_tuple();
    return morfo_test::report();
}
