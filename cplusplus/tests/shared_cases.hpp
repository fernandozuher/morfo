#ifndef SHARED_CASES_HPP
#define SHARED_CASES_HPP

// Runs the shared case files of tests/shared/cases against a function given as
// a callable. The format is described in tests/shared/model.py. Include after
// `import std;`, as morfo_test.hpp must be.

#include "morfo_test.hpp"

namespace shared {

inline std::string unescape(std::string_view s)
{
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%') {
            out.push_back(static_cast<char>(std::stoi(std::string{s.substr(i + 1, 2)}, nullptr, 16)));
            i += 2;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

inline std::string escape(std::string_view s)
{
    std::string out = "\"";
    for (char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        if (std::string_view{"%\",[]{}:"}.contains(ch) || c < 0x20 || c == 0x7F) {
            out += std::format("%{:02X}", c);
        } else {
            out.push_back(ch);
        }
    }
    return out + '"';
}

inline std::vector<std::string_view> split(std::string_view inside)
{
    std::vector<std::string_view> out;
    if (inside.empty()) {
        return out;
    }
    for (auto part : std::views::split(inside, ',')) {
        out.emplace_back(part.begin(), part.end());
    }
    return out;
}

inline std::string_view inside(std::string_view field)
{
    return field.substr(1, field.size() - 2);
}

inline double number_of(std::string_view text)
{
    if (text == "nan") {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (text == "inf") {
        return std::numeric_limits<double>::infinity();
    }
    if (text == "-inf") {
        return -std::numeric_limits<double>::infinity();
    }
    return std::stod(std::string{text});
}

struct row {
    std::vector<std::string> fields;

    std::string_view field(std::size_t i) const { return fields.at(3 + i); }

    int integer(std::size_t i) const { return std::stoi(std::string{field(i)}); }

    double number(std::size_t i) const { return number_of(field(i)); }

    std::vector<int> ints(std::size_t i) const
    {
        std::vector<int> out;
        for (auto part : split(inside(field(i)))) {
            out.push_back(std::stoi(std::string{part}));
        }
        return out;
    }

    std::vector<double> doubles(std::size_t i) const
    {
        std::vector<double> out;
        for (auto part : split(inside(field(i)))) {
            out.push_back(number_of(part));
        }
        return out;
    }

    std::string str(std::size_t i) const { return unescape(inside(field(i))); }

    std::vector<std::string> strs(std::size_t i) const
    {
        std::vector<std::string> out;
        for (auto part : split(inside(field(i)))) {
            out.push_back(unescape(inside(part)));
        }
        return out;
    }

    std::vector<std::optional<int>> nints(std::size_t i) const
    {
        std::vector<std::optional<int>> out;
        for (auto part : split(inside(field(i)))) {
            out.push_back(part == "null" ? std::nullopt : std::optional{std::stoi(std::string{part})});
        }
        return out;
    }
};

// Helpers the generated calls use.
inline bool even(int x) { return x % 2 == 0; }
inline int key3(int x) { return std::abs(x) % 3; }
inline int maxf(int a, int b) { return std::max(a, b); }

template<class T>
concept map_like = requires { typename T::mapped_type; };

template<class T>
std::string render_value(T&& value);

template<class R>
std::string render_range(R&& range)
{
    std::string out = "[";
    bool first = true;
    for (auto&& item : range) {
        if (!first) {
            out.push_back(',');
        }
        first = false;
        out += render_value(item);
    }
    return out + "]";
}

template<class M>
std::string render_map(const M& m)
{
    std::vector<std::pair<typename M::key_type, std::string>> items;
    for (const auto& [k, v] : m) {
        items.emplace_back(k, render_value(v));
    }
    std::ranges::sort(items);
    std::string out = "{";
    bool first = true;
    for (const auto& [k, v] : items) {
        if (!first) {
            out.push_back(',');
        }
        first = false;
        out += std::format("{}:{}", render_value(k), v);
    }
    return out + "}";
}

template<class T>
std::string render_value(T&& value)
{
    using V = std::remove_cvref_t<T>;
    if constexpr (std::same_as<V, bool>) {
        return value ? "true" : "false";
    } else if constexpr (std::integral<V>) {
        return std::to_string(value);
    } else if constexpr (std::floating_point<V>) {
        return std::format("~{}", value);
    } else if constexpr (std::same_as<V, std::string> || std::same_as<V, std::string_view>) {
        return escape(value);
    } else if constexpr (map_like<V>) {
        return render_map(value);
    } else if constexpr (requires { value.first; value.second; }) {
        return std::format("[{},{}]", render_value(value.first), render_value(value.second));
    } else if constexpr (requires { value.has_value(); }) {
        return value.has_value() ? render_value(*value) : std::string{"null"};
    } else {
        return render_range(std::forward<T>(value));
    }
}

inline bool numbers_equal(std::string_view a, std::string_view b)
{
    const double x = number_of(a);
    const double y = number_of(b);
    if (std::isnan(x) || std::isnan(y)) {
        return std::isnan(x) && std::isnan(y);
    }
    return x == y && std::signbit(x) == std::signbit(y);
}

inline std::vector<std::string_view> numeric_tokens(std::string_view s)
{
    if (!s.empty() && s[0] == '~') {
        s.remove_prefix(1);
    }
    std::vector<std::string_view> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i) {
        if (i == s.size() || s[i] == '[' || s[i] == ']' || s[i] == ',') {
            if (i > start) {
                out.push_back(s.substr(start, i - start));
            }
            start = i + 1;
        }
    }
    return out;
}

inline bool matches(std::string_view actual, std::string_view expected)
{
    if (actual.contains('~') || expected.contains('~')) {
        const auto a = numeric_tokens(actual);
        const auto b = numeric_tokens(expected);
        return std::ranges::equal(a, b, numbers_equal);
    }
    return actual == expected;
}

template<class F>
void run(std::string_view name, F fn)
{
    const auto path = std::format("{}/{}.txt", MORFO_SHARED_CASES, name);
    std::ifstream file{path};
    if (!file) {
        morfo_test::record(false, path.c_str(), 0, "cannot open case file");
        return;
    }
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        row r;
        for (auto part : std::views::split(line, '\t')) {
            r.fields.emplace_back(part.begin(), part.end());
        }
        const auto& ports = r.fields[1];
        if (ports != "*" && !std::ranges::contains(std::views::split(ports, ',') | std::views::transform([](auto p) { return std::string_view{p}; }), std::string_view{"cpp"})) {
            continue;
        }
        const auto& expected = r.fields.back();
        std::string actual;
        try {
            actual = fn(r);
        } catch (...) {
            actual = "!";
        }
        ++morfo_test::checks_run;
        if (!matches(actual, expected)) {
            ++morfo_test::checks_failed;
            std::println(std::cerr, "case {} concern \"{}\": expected {}, got {}", r.fields[0], r.fields[2], expected, actual);
        }
    }
}

} // namespace shared

using shared::even;
using shared::key3;
using shared::maxf;

template<class T>
std::string render(T&& value)
{
    return shared::render_value(std::forward<T>(value));
}

#endif
