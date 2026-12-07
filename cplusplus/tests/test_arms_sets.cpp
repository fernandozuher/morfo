// is_subset, is_superset and is_disjoint over every set shape the concept
// admits: the standard set and map templates, a sequence on the walked side,
// and sets written by hand.
import std;
import morfo;

#include "test_support.hpp"

using support::for_each_type;

namespace {

// A sorted, sized, iterable set of its own: what `contains` and the range
// protocol ask, and nothing from the standard library's set interface.
class hand_set {
    std::vector<int> values_;

public:
    hand_set() = default;
    hand_set(std::initializer_list<int> values) : values_(values) {}
    bool contains(int x) const { return std::ranges::find(values_, x) != values_.end(); }
    auto begin() const { return values_.begin(); }
    auto end() const { return values_.end(); }
    std::size_t size() const { return values_.size(); }
};

// Answers membership and nothing else: no iteration and no size.
struct membership_only {
    int low;
    int high;
    bool contains(int x) const { return low <= x && x < high; }
};

// A set whose iteration has no size: the size shortcut must step aside.
class unsized_set {
    std::vector<int> values_;

public:
    unsized_set(std::initializer_list<int> values) : values_(values) {}
    bool contains(int x) const { return std::ranges::find(values_, x) != values_.end(); }
    auto begin() const { return std::counted_iterator{values_.begin(), std::ssize(values_)}; }
    auto end() const { return std::default_sentinel; }
    void size() const = delete;
};

template<class S, class O>
concept can_subset = requires(const S& s, const O& o) { morfo::is_subset(s, o); };
template<class S, class O>
concept can_superset = requires(const S& s, const O& o) { morfo::is_superset(s, o); };
template<class S, class O>
concept can_disjoint = requires(const S& s, const O& o) { morfo::is_disjoint(s, o); };

// A vector has no contains, so it can be the walked side and never the asked one.
static_assert(can_subset<std::vector<int>, std::set<int>>);
static_assert(!can_subset<std::set<int>, std::vector<int>>);
static_assert(can_superset<std::set<int>, std::vector<int>>);
static_assert(!can_superset<std::vector<int>, std::set<int>>);
static_assert(can_disjoint<std::vector<int>, std::set<int>>);
static_assert(!can_disjoint<std::set<int>, std::vector<int>>);
// The asked side needs no iteration at all.
static_assert(can_subset<std::vector<int>, membership_only>);
static_assert(!can_subset<membership_only, std::set<int>>);
static_assert(can_superset<membership_only, std::vector<int>>);
static_assert(!can_superset<std::set<int>, membership_only>);
// A map answers for its keys, and walks pairs, which a set of int cannot answer.
static_assert(can_subset<std::set<int>, std::map<int, int>>);
static_assert(!can_subset<std::map<int, int>, std::set<int>>);
static_assert(can_superset<std::map<int, int>, std::set<int>>);
static_assert(can_disjoint<std::set<int>, std::map<int, int>>);
static_assert(!can_disjoint<std::map<int, int>, std::set<int>>);
// A range only one pass long cannot be walked through a const reference.
static_assert(!can_subset<support::one_pass<int>, std::set<int>>);
static_assert(!can_superset<std::set<int>, support::one_pass<int>>);

template<class T>
T of(std::initializer_list<int> values)
{
    using K = std::ranges::range_value_t<T>;
    return values | std::views::transform([](int x) { return static_cast<K>(x); }) | std::ranges::to<T>();
}

template<class S, class O>
void all_three()
{
    const S empty_s = of<S>({});
    const S small = of<S>({1, 2});
    const O big = of<O>({1, 2, 3});
    const O other_empty = of<O>({});
    const O equal = of<O>({1, 2});
    const O apart = of<O>({5, 6});
    const O crossing = of<O>({2, 9});

    CHECK(morfo::is_subset(small, big));
    CHECK(!morfo::is_subset(small, other_empty));
    CHECK(morfo::is_subset(small, equal));
    CHECK(!morfo::is_subset(small, crossing));
    CHECK(morfo::is_subset(empty_s, big));
    CHECK(morfo::is_subset(empty_s, other_empty));

    CHECK(morfo::is_superset(small, equal));
    CHECK(!morfo::is_superset(small, big));
    CHECK(morfo::is_superset(small, other_empty));
    CHECK(!morfo::is_superset(empty_s, big));
    CHECK(morfo::is_superset(empty_s, other_empty));

    CHECK(morfo::is_disjoint(small, apart));
    CHECK(!morfo::is_disjoint(small, crossing));
    CHECK(!morfo::is_disjoint(small, equal));
    CHECK(morfo::is_disjoint(small, other_empty));
    CHECK(morfo::is_disjoint(empty_s, big));
    CHECK(morfo::is_disjoint(empty_s, other_empty));
}

template<class... Ss>
struct pairs_with {
    template<class... Os>
    static void run()
    {
        for_each_type<Ss...>([]<class S>() { for_each_type<Os...>([]<class O>() { all_three<S, O>(); }); });
    }
};

void sequences_on_the_walked_side()
{
    const std::set<int> asked{1, 2, 3};
    CHECK(morfo::is_subset(std::vector<int>{1, 3}, asked));
    CHECK(!morfo::is_subset(std::vector<int>{1, 4}, asked));
    CHECK(morfo::is_subset(std::list<int>{2, 3}, asked));
    CHECK(morfo::is_subset(std::deque<int>{2}, asked));
    CHECK(morfo::is_subset(std::array<int, 2>{1, 2}, asked));
    const int raw[]{1, 2};
    CHECK(morfo::is_subset(raw, asked));
    CHECK(morfo::is_subset(std::span<const int>{raw}, asked));
    CHECK(morfo::is_subset(std::views::iota(1, 3), asked));
    CHECK(!morfo::is_subset(std::views::iota(1, 9), asked));

    CHECK(morfo::is_superset(asked, std::vector<int>{1, 3}));
    CHECK(!morfo::is_superset(asked, std::list<int>{1, 4}));
    CHECK(morfo::is_superset(asked, raw));
    CHECK(morfo::is_superset(asked, std::views::iota(1, 3)));

    CHECK(morfo::is_disjoint(std::vector<int>{7, 8}, asked));
    CHECK(!morfo::is_disjoint(std::list<int>{7, 3}, asked));
    CHECK(morfo::is_disjoint(std::views::iota(4, 9), asked));
}

void hand_written_sets()
{
    const hand_set a{1, 2};
    const hand_set b{1, 2, 3};
    const hand_set c{5, 6};
    CHECK(morfo::is_subset(a, b));
    CHECK(!morfo::is_subset(b, a));
    CHECK(morfo::is_superset(b, a));
    CHECK(!morfo::is_superset(a, b));
    CHECK(morfo::is_disjoint(a, c));
    CHECK(!morfo::is_disjoint(a, b));
    CHECK(morfo::is_subset(hand_set{}, hand_set{}));
    CHECK(morfo::is_disjoint(hand_set{}, hand_set{}));
    CHECK(morfo::is_subset(std::set<int>{1}, a));
    CHECK(morfo::is_superset(a, std::set<int>{1}));

    const membership_only range_1_to_9{1, 10};
    CHECK(morfo::is_subset(std::vector<int>{1, 9}, range_1_to_9));
    CHECK(!morfo::is_subset(std::vector<int>{1, 10}, range_1_to_9));
    CHECK(morfo::is_superset(range_1_to_9, std::vector<int>{1, 9}));
    CHECK(!morfo::is_superset(range_1_to_9, std::vector<int>{0}));
    CHECK(morfo::is_disjoint(std::vector<int>{0, 10}, range_1_to_9));

    // Without a size to compare, the size shortcut has no bearing on the answer.
    const unsized_set no_size{1, 2, 3};
    CHECK(morfo::is_subset(no_size, hand_set{1, 2, 3}));
    CHECK(!morfo::is_subset(no_size, hand_set{1, 2}));
    CHECK(morfo::is_superset(no_size, hand_set{1, 2}));
    CHECK(!morfo::is_superset(no_size, hand_set{1, 9}));
    CHECK(morfo::is_disjoint(no_size, hand_set{4}));
    CHECK(!morfo::is_disjoint(no_size, hand_set{3}));
}

void maps_answer_for_their_keys()
{
    const std::map<int, std::string> by_key{{1, "a"}, {2, "b"}};
    const std::unordered_map<int, int> hashed{{1, 10}, {2, 20}, {3, 30}};

    CHECK(morfo::is_subset(std::vector<int>{1, 2}, by_key));
    CHECK(!morfo::is_subset(std::vector<int>{3}, by_key));
    CHECK(morfo::is_superset(by_key, std::set<int>{1}));
    CHECK(!morfo::is_superset(by_key, std::set<int>{9}));
    CHECK(morfo::is_disjoint(std::set<int>{9}, by_key));
    CHECK(!morfo::is_disjoint(std::set<int>{2}, by_key));
    CHECK(morfo::is_subset(std::set<int>{1, 3}, hashed));
    CHECK(morfo::is_superset(hashed, std::vector<int>{2, 3}));
    CHECK(morfo::is_disjoint(std::vector<int>{4}, hashed));
    CHECK(morfo::is_subset(std::vector<int>{1, 2}, std::multimap<int, int>{{1, 1}, {2, 2}}));
    CHECK(morfo::is_subset(std::vector<int>{1, 2}, std::flat_map<int, int>{{1, 1}, {2, 2}}));
}

void lookups_by_another_type()
{
    const std::set<std::string, std::less<>> transparent{"a", "b"};
    const std::vector<std::string_view> needles{"a", "b"};
    CHECK(morfo::is_subset(needles, transparent));
    CHECK(morfo::is_superset(transparent, needles));
    CHECK(!morfo::is_disjoint(needles, transparent));

    const std::unordered_set<std::string> names{"x", "y"};
    const std::vector<const char*> literals{"x"};
    CHECK(morfo::is_subset(literals, names));
    CHECK(morfo::is_superset(names, literals));

    // The element of the walked side converts to the key of the asked side.
    CHECK(morfo::is_subset(std::set<short>{1, 2}, std::set<long long>{1, 2, 3}));
    CHECK(morfo::is_superset(std::set<long long>{1, 2, 3}, std::set<short>{1, 2}));
    CHECK(morfo::is_disjoint(std::set<short>{1}, std::set<long long>{2}));

    // A string answers contains(char) and walks its chars.
    CHECK(morfo::is_subset(std::string{"ab"}, std::string{"abc"}));
    CHECK(!morfo::is_subset(std::string{"az"}, std::string{"abc"}));
    CHECK(morfo::is_disjoint(std::string{"xy"}, std::string{"abc"}));
    CHECK(morfo::is_subset(std::string_view{"ab"}, std::string_view{"abc"}));
}

void the_size_shortcut_on_a_multiset()
{
    // The doc's own caveat: duplicates are judged by size rather than by cardinality.
    CHECK(!morfo::is_subset(std::multiset<int>{1, 1, 1}, std::set<int>{1}));
    CHECK(!morfo::is_superset(std::set<int>{1}, std::multiset<int>{1, 1, 1}));
    CHECK(morfo::is_subset(std::multiset<int>{1, 1}, std::set<int>{1, 2, 3}));
    // is_disjoint has no shortcut of that kind, so the same duplicates change nothing.
    CHECK(!morfo::is_disjoint(std::multiset<int>{1, 1, 1}, std::set<int>{1}));
    CHECK(morfo::is_disjoint(std::multiset<int>{1, 1, 1}, std::set<int>{2}));
}

void ordering_does_not_matter()
{
    CHECK(morfo::is_subset(std::vector<int>{3, 1, 2}, std::unordered_set<int>{2, 1, 3}));
    CHECK(morfo::is_superset(std::unordered_set<int>{3, 2, 1}, std::vector<int>{2, 3}));
    CHECK(morfo::is_subset(std::set<int, std::greater<>>{1, 2}, std::set<int>{1, 2}));
}

constexpr bool in_constant_expression()
{
    struct small_set {
        int a[3];
        constexpr bool contains(int x) const { return x == a[0] || x == a[1] || x == a[2]; }
        constexpr const int* begin() const { return a; }
        constexpr const int* end() const { return a + 3; }
        constexpr std::size_t size() const { return 3; }
    };
    const small_set s{{1, 2, 3}};
    const small_set t{{1, 2, 4}};
    const std::array<int, 2> walked{1, 2};
    return morfo::is_subset(walked, s) && morfo::is_superset(s, walked) && !morfo::is_subset(s, t)
        && !morfo::is_disjoint(s, t);
}

static_assert(in_constant_expression());

static_assert(std::same_as<decltype(morfo::is_subset(std::vector<int>{}, std::set<int>{})), bool>);
static_assert(std::same_as<decltype(morfo::is_superset(std::set<int>{}, std::vector<int>{})), bool>);
static_assert(std::same_as<decltype(morfo::is_disjoint(std::vector<int>{}, std::set<int>{})), bool>);

} // namespace

int main()
{
    using a_set = std::set<int>;
    using a_multiset = std::multiset<int>;
    using an_unordered_set = std::unordered_set<int>;
    using an_unordered_multiset = std::unordered_multiset<int>;
    using a_flat_set = std::flat_set<int>;
    using a_flat_multiset = std::flat_multiset<int>;
    pairs_with<a_set, a_multiset, an_unordered_set, an_unordered_multiset, a_flat_set, a_flat_multiset>::run<
        a_set, a_multiset, an_unordered_set, an_unordered_multiset, a_flat_set, a_flat_multiset>();
    all_three<std::set<long>, std::set<long>>();
    all_three<std::unordered_set<short>, std::set<short>>();
    sequences_on_the_walked_side();
    hand_written_sets();
    maps_answer_for_their_keys();
    lookups_by_another_type();
    the_size_shortcut_on_a_multiset();
    ordering_does_not_matter();
    return morfo_test::report();
}
