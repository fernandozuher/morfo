// The Concern rows that state a cost, counted: comparisons, hashes, copies and
// moves through a counting element, lookups through counting sets, and
// allocations through a replaced global operator new. Nothing here measures
// time; the rows that only time can show are in tests/local/growth.py.
import std;
import morfo;

#include "test_support.hpp"

using support::once;

namespace {

std::size_t news = 0;
std::size_t deletes = 0;
std::size_t bytes_asked = 0;
bool counting = false;

void start_counting()
{
    news = 0;
    deletes = 0;
    bytes_asked = 0;
    counting = true;
}

void stop_counting()
{
    counting = false;
}

struct tracked {
    int value = 0;
    static inline std::size_t copies = 0;
    static inline std::size_t moves = 0;
    static inline std::size_t equal_calls = 0;
    static inline std::size_t hash_calls = 0;

    static void reset()
    {
        copies = 0;
        moves = 0;
        equal_calls = 0;
        hash_calls = 0;
    }

    tracked() = default;
    tracked(int v) : value(v) {}
    tracked(const tracked& other) : value(other.value) { ++copies; }
    tracked(tracked&& other) noexcept : value(other.value) { ++moves; }
    tracked& operator=(const tracked& other)
    {
        value = other.value;
        ++copies;
        return *this;
    }
    tracked& operator=(tracked&& other) noexcept
    {
        value = other.value;
        ++moves;
        return *this;
    }

    friend bool operator==(const tracked& a, const tracked& b)
    {
        ++equal_calls;
        return a.value == b.value;
    }
    friend bool operator<(const tracked& a, const tracked& b) { return a.value < b.value; }
};

// Not noexcept, so libstdc++ stores each hash and a rehash does not call it again.
struct counting_hash {
    std::size_t operator()(int value) const
    {
        ++tracked::hash_calls;
        return static_cast<std::size_t>(value);
    }
};

// A set whose answers are counted, and that can be walked.
class counted_set {
    std::vector<int> values_;

public:
    static inline std::size_t lookups = 0;

    explicit counted_set(std::vector<int> values) : values_(std::move(values)) {}
    bool contains(int x) const
    {
        ++lookups;
        return std::ranges::find(values_, x) != values_.end();
    }
    auto begin() const { return values_.begin(); }
    auto end() const { return values_.end(); }
    std::size_t size() const { return values_.size(); }
};

std::vector<int> from_zero(int n)
{
    std::vector<int> out(static_cast<std::size_t>(n));
    std::iota(out.begin(), out.end(), 0);
    return out;
}

} // namespace

template<>
struct std::hash<tracked> {
    std::size_t operator()(const tracked& t) const
    {
        ++tracked::hash_calls;
        return static_cast<std::size_t>(t.value);
    }
};

void* operator new(std::size_t size)
{
    if (counting) {
        ++news;
        bytes_asked += size;
    }
    void* p = std::malloc(size == 0 ? 1 : size);
    if (p == nullptr) {
        throw std::bad_alloc{};
    }
    return p;
}

void operator delete(void* p) noexcept
{
    if (counting && p != nullptr) {
        ++deletes;
    }
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept
{
    if (counting && p != nullptr) {
        ++deletes;
    }
    std::free(p);
}

namespace {

void reduce_many_is_n_times_k_in_one_pass()
{
    std::vector<tracked> values;
    for (int i = 0; i < 100; ++i) {
        values.emplace_back(i);
    }
    std::size_t first = 0;
    std::size_t second = 0;
    tracked::reset();
    start_counting();
    const auto result = morfo::reduce_many(
        values,
        [&first](int acc, const tracked& x) {
            ++first;
            return acc + x.value;
        },
        0,
        [&second](long acc, const tracked& x) {
            ++second;
            return acc + x.value;
        },
        0L);
    stop_counting();
    CHECK(first == 100);
    CHECK(second == 100);
    CHECK(news == 0);
    CHECK(tracked::copies == 0);
    CHECK(std::get<0>(result) == 4950);
    CHECK(std::get<1>(result) == 4950L);

    auto single = once<int>({1, 2, 3});
    (void)morfo::reduce_many(single, std::plus<>{}, 0);
    CHECK(single.begins() == 1);
}

void distinct_is_one_hash_and_two_copies_per_new_element()
{
    std::vector<tracked> values;
    for (int i = 0; i < 2000; ++i) {
        values.emplace_back(i % 500);
    }
    tracked::reset();
    start_counting();
    const auto out = morfo::distinct(values);
    stop_counting();
    CHECK(out.size() == 500);
    CHECK(tracked::hash_calls == 2000);
    // With the identity hash, every duplicate meets exactly its own first copy.
    CHECK(tracked::equal_calls <= 2000);
    // One copy into the set and one into the result, per element kept.
    CHECK(tracked::copies == 2 * 500);
    // The result's one reserve, the set's bucket array, and a node per kept element.
    CHECK(news <= 500 + 3);

    tracked::reset();
    const std::vector<tracked> doubled_input = [&] {
        std::vector<tracked> v;
        for (int i = 0; i < 4000; ++i) {
            v.emplace_back(i % 1000);
        }
        return v;
    }();
    tracked::reset();
    (void)morfo::distinct(doubled_input);
    CHECK(tracked::hash_calls == 4000);
    CHECK(tracked::equal_calls <= 4000);
}

void group_by_calls_the_key_once_and_hashes_once_per_element()
{
    const std::vector<int> values = from_zero(1000);
    std::size_t key_calls = 0;
    tracked::reset();
    const auto groups = morfo::group_by<std::unordered_map<int, std::vector<int>, counting_hash>>(values, [&key_calls](int x) {
        ++key_calls;
        return x % 7;
    });
    CHECK(groups.size() == 7);
    CHECK(key_calls == 1000);
    CHECK(tracked::hash_calls == 1000);
}

void zip_longest_allocates_once_when_it_can_size()
{
    std::vector<tracked> a;
    std::vector<tracked> b;
    for (int i = 0; i < 100; ++i) {
        a.emplace_back(i);
    }
    for (int i = 0; i < 40; ++i) {
        b.emplace_back(i);
    }
    const tracked fill{-1};
    tracked::reset();
    start_counting();
    const auto paired = morfo::zip_longest(a, b, fill);
    stop_counting();
    CHECK(paired.size() == 100);
    CHECK(news == 1);
    // Two elements copied into each pair: from a and b, or from a and the fill.
    CHECK(tracked::copies == 2 * 100);

    tracked::reset();
    start_counting();
    const auto paired_right = morfo::zip_longest(b, a, fill);
    stop_counting();
    CHECK(paired_right.size() == 100);
    CHECK(news == 1);
    CHECK(tracked::copies == 2 * 100);
}

void selections_are_one_allocation_and_r_copies_per_item()
{
    std::vector<tracked> values;
    for (int i = 0; i < 20; ++i) {
        values.emplace_back(i);
    }

    start_counting();
    auto view = morfo::combinations(values, 4);
    const std::size_t after_call = news;
    auto it = view.begin();
    const std::size_t after_begin = news;
    const std::size_t bytes_for_state = bytes_asked;
    tracked::reset();
    const auto first = *it;
    const std::size_t after_deref = news;
    stop_counting();
    CHECK(after_call == 0);
    CHECK(after_begin == 1);
    CHECK(bytes_for_state == 4 * sizeof(std::size_t));
    CHECK(after_deref == after_begin + 1);
    CHECK(tracked::copies == 4);
    CHECK(first.size() == 4);

    // Advancing touches only the indices: nothing allocated, no element copied.
    tracked::reset();
    start_counting();
    for (int i = 0; i < 100; ++i) {
        ++it;
    }
    stop_counting();
    CHECK(news == 0);
    CHECK(tracked::copies == 0);

    // The index state does not grow with the input.
    std::vector<tracked> large(100000);
    start_counting();
    auto over_large = morfo::combinations(large, 4);
    (void)over_large.begin();
    const std::size_t bytes_large = bytes_asked;
    stop_counting();
    CHECK(bytes_large == 4 * sizeof(std::size_t));

    start_counting();
    auto perm = morfo::permutations(values, 3);
    auto p = perm.begin();
    const std::size_t perm_begin = news;
    const std::size_t perm_bytes = bytes_asked;
    tracked::reset();
    const auto one = *p;
    const std::size_t perm_deref = news;
    stop_counting();
    CHECK(perm_begin == 2);
    CHECK(perm_bytes == (20 + 3) * sizeof(std::size_t));
    CHECK(perm_deref == perm_begin + 1);
    CHECK(tracked::copies == 3);
    CHECK(one.size() == 3);

    start_counting();
    for (int i = 0; i < 100; ++i) {
        ++p;
    }
    stop_counting();
    CHECK(news == 0);

    start_counting();
    auto zero = morfo::combinations(values, 0);
    auto z = zero.begin();
    const std::size_t zero_begin = news;
    const auto empty = *z;
    const std::size_t zero_deref = news;
    stop_counting();
    CHECK(zero_begin == 0);
    CHECK(zero_deref == 0);
    CHECK(empty.empty());
}

void set_relations_are_min_lookups()
{
    const counted_set small{{0, 1, 2}};
    const counted_set large{from_zero(1000)};
    const counted_set apart{{5000, 5001, 5002}};
    const std::vector<int> walked{5000, 5001, 5002};

    const auto lookups_for = [](auto&& call) {
        counted_set::lookups = 0;
        start_counting();
        (void)call();
        stop_counting();
        return std::pair{counted_set::lookups, news};
    };

    CHECK((lookups_for([&] { return morfo::is_subset(small, large); }) == std::pair<std::size_t, std::size_t>{3, 0}));
    CHECK((lookups_for([&] { return morfo::is_superset(large, small); }) == std::pair<std::size_t, std::size_t>{3, 0}));
    CHECK((lookups_for([&] { return morfo::is_disjoint(small, apart); }) == std::pair<std::size_t, std::size_t>{3, 0}));

    // Larger against smaller answers from the size test alone.
    CHECK((lookups_for([&] { return morfo::is_subset(large, small); }) == std::pair<std::size_t, std::size_t>{0, 0}));
    CHECK((lookups_for([&] { return morfo::is_superset(small, large); }) == std::pair<std::size_t, std::size_t>{0, 0}));

    // is_disjoint walks whichever side is smaller when both can be asked.
    CHECK((lookups_for([&] { return morfo::is_disjoint(large, apart); }).first == 3));
    CHECK((lookups_for([&] { return morfo::is_disjoint(apart, large); }).first == 3));
    CHECK((lookups_for([&] { return morfo::is_disjoint(large, small); }).first <= 3));

    // Early exit at the first deciding element.
    const counted_set stops{{9999, 0, 1}};
    CHECK((lookups_for([&] { return morfo::is_subset(stops, large); }).first == 1));
    const counted_set first_shared{{0, 7777, 8888}};
    CHECK((lookups_for([&] { return morfo::is_disjoint(first_shared, large); }).first == 1));
    CHECK((lookups_for([&] { return morfo::is_superset(small, std::vector<int>{9999, 1}); }).first == 1));

    // Only `other` can be asked, so the walk is over s whatever its size.
    CHECK((lookups_for([&] { return morfo::is_disjoint(walked, large); }).first == 3));
}

void strings_allocate_what_the_rows_say()
{
    const std::string haystack(2000, 'a');
    const std::string blanks = std::string(50, ' ') + std::string(1000, 'x') + std::string(50, ' ');

    start_counting();
    const std::size_t found = morfo::count_substring(haystack, "aa");
    const std::size_t count_news = news;
    stop_counting();
    CHECK(found == 1000);
    CHECK(count_news == 0);

    start_counting();
    const std::string repeated = morfo::repeat("abcd", 500);
    const std::size_t repeat_news = news;
    stop_counting();
    CHECK(repeated.size() == 2000);
    CHECK(repeat_news == 1);

    start_counting();
    const std::string reversed = morfo::reverse(haystack);
    const std::size_t reverse_news = news;
    stop_counting();
    CHECK(reversed.size() == 2000);
    CHECK(reverse_news == 1);

    start_counting();
    const std::string trimmed = morfo::trim(blanks);
    const std::size_t trim_news = news;
    const std::string trimmed_start = morfo::trim_start(blanks);
    const std::size_t trim_start_news = news - trim_news;
    const std::string trimmed_end = morfo::trim_end(blanks);
    const std::size_t trim_end_news = news - trim_news - trim_start_news;
    stop_counting();
    CHECK(trimmed.size() == 1000);
    CHECK(trim_news == 1);
    CHECK(trim_start_news == 1);
    CHECK(trim_end_news == 1);

    start_counting();
    const std::string replaced = morfo::replace_all(haystack, "a", "b");
    const std::size_t replace_all_news = news;
    stop_counting();
    CHECK(replaced.size() == 2000);
    // reserve(s.size()) is enough when the replacement is no longer than the match.
    CHECK(replace_all_news == 1);

    const std::string longer = std::string(10, 'x') + "ab" + std::string(2000, 'y');
    start_counting();
    const std::string first_replaced = morfo::replace_first(longer, "ab", "abc");
    const std::size_t replace_first_news = news;
    stop_counting();
    CHECK(first_replaced.size() == 2013);
    CHECK(replace_first_news == 1);

    start_counting();
    const auto pieces = morfo::split_n(haystack, "a", 1);
    const std::size_t split_news = news;
    stop_counting();
    CHECK(pieces.size() == 1);
    CHECK(split_news <= 2);
}

void no_allocation_where_there_should_be_none()
{
    std::vector<int> values = from_zero(1000);
    int raw_buffer[64]{};

    start_counting();
    (void)morfo::sum(values);
    (void)morfo::gcd(values);
    (void)morfo::lcm(values);
    (void)morfo::sign(-3);
    (void)morfo::mod_pow(3LL, 1'000'000'000LL, 1'000'000'007LL);
    (void)morfo::at(values, -1);
    (void)morfo::is_disjoint(values, std::span<const int>{raw_buffer}.first(0) | std::views::all
                                         | std::views::transform([](int x) { return x; })
                                         | std::ranges::to<std::set<int>>());
    morfo::unique(values);
    stop_counting();
    // The empty std::set above asked for nothing either.
    CHECK(news == 0);
}

void float_sum_keeps_only_a_few_partials()
{
    // Non-overlapping partials stay few, so the list grows a handful of times, whatever the count.
    std::vector<double> fractions;
    for (int i = 1; i <= 100000; ++i) {
        fractions.push_back(1.0 / i);
    }
    start_counting();
    (void)morfo::sum(fractions);
    stop_counting();
    CHECK(news < 40);
}

void a_line_of_strings_is_one_allocation_a_token()
{
    // Past any small-string buffer, so each token is an allocation of its own.
    const std::size_t tokens = 1000;
    const std::string token(40, 'x');
    std::string text;
    for (std::size_t i = 0; i < tokens; ++i) {
        text += token;
        text += ' ';
    }
    text += '\n';
    const std::string twice = text + text;

    // The line, the tokens, and the result as it doubles: no stream and no
    // second string for each token.
    std::istringstream eager{twice};
    start_counting();
    const auto all = morfo::readln<std::vector<std::string>>(eager);
    stop_counting();
    CHECK(all.size() == tokens && all.back() == token);
    CHECK(news >= tokens && news <= tokens + 40);

    // The same line read lazily: the view's state, and a token at a time.
    std::size_t count = 0;
    start_counting();
    for (const std::string& one : morfo::readln<std::string>(eager)) {
        count += one.size() == token.size();
    }
    stop_counting();
    CHECK(count == tokens);
    CHECK(news >= tokens && news <= tokens + 40);

    // A number is read from the line itself.
    std::string digits;
    for (std::size_t i = 0; i < tokens; ++i) {
        digits += "1234567890123456789012345678901234567890e-30 ";
    }
    std::istringstream numbers{digits};
    start_counting();
    const auto values = morfo::readln<std::vector<double>>(numbers);
    stop_counting();
    CHECK(values.size() == tokens);
    CHECK(news <= 40);
}

} // namespace

int main()
{
    a_line_of_strings_is_one_allocation_a_token();
    reduce_many_is_n_times_k_in_one_pass();
    distinct_is_one_hash_and_two_copies_per_new_element();
    group_by_calls_the_key_once_and_hashes_once_per_element();
    zip_longest_allocates_once_when_it_can_size();
    selections_are_one_allocation_and_r_copies_per_item();
    set_relations_are_min_lookups();
    strings_allocate_what_the_rows_say();
    no_allocation_where_there_should_be_none();
    float_sum_keeps_only_a_few_partials();
    return morfo_test::report();
}
