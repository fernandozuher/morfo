// How the work grows when the input doubles, for the cost rows nothing can
// count: the string scans and mod_pow's O(log exp). Prints seconds for sizes
// 1..16 times a base; growth.py prints the ratios. Timing, so never in CTest.
import std;
import morfo;

#include "../morfo_test.hpp"

namespace {

template<class F>
double seconds(F f, int repeat)
{
    using clock = std::chrono::steady_clock;
    const auto started = clock::now();
    for (int i = 0; i < repeat; ++i) {
        f();
    }
    return std::chrono::duration<double>(clock::now() - started).count();
}

template<class Make>
void row(std::string_view name, Make make, std::size_t base, int repeat)
{
    std::print("{}", name);
    for (std::size_t scale : {1U, 2U, 4U, 8U, 16U}) {
        const auto work = make(base * scale);
        std::print(" {:.6f}", seconds(work, repeat));
    }
    std::println("");
}

std::size_t sink = 0;

} // namespace

int main()
{
    row("count_substring-worst",
        [](std::size_t n) {
            return [text = std::string(n, 'a'), needle = std::string(16, 'a') + "b"] {
                sink += morfo::count_substring(text, needle);
            };
        },
        4000, 40);
    row("replace_all-worst",
        [](std::size_t n) {
            return [text = std::string(n, 'a'), needle = std::string(16, 'a') + "b"] {
                sink += morfo::replace_all(text, needle, "x").size();
            };
        },
        4000, 40);
    row("replace_first",
        [](std::size_t n) { return [text = std::string(n, 'a')] { sink += morfo::replace_first(text, "b", "x").size(); }; },
        20000, 200);
    row("reverse",
        [](std::size_t n) { return [text = std::string(n, 'a')] { sink += morfo::reverse(text).size(); }; },
        20000, 200);
    row("split_n",
        [](std::size_t n) { return [text = std::string(n, 'a')] { sink += morfo::split_n(text, "b", 9).size(); }; },
        20000, 200);
    row("trim",
        [](std::size_t n) { return [text = std::string(n, ' ') + "x"] { sink += morfo::trim(text).size(); }; },
        20000, 200);
    row("repeat",
        [](std::size_t n) { return [n] { sink += morfo::repeat("abcd", n).size(); }; },
        20000, 200);

    std::print("mod_pow-by-exp-bits");
    for (const int bits : {8, 16, 24, 32, 48, 63}) {
        const long long exponent = (1LL << bits) - 1;
        const double taken = seconds([exponent] { sink += static_cast<std::size_t>(morfo::mod_pow(3LL, exponent, 1'000'000'007LL)); }, 2000000);
        std::print(" {}:{:.6f}", bits, taken);
    }
    std::println("");
    std::println(std::cerr, "(ignore: {})", sink);
    return 0;
}
