#ifndef MORFO_TEST_HPP
#define MORFO_TEST_HPP

// The assertions of the C++ test suite, and nothing else: a check that fails
// reports its file and line and the run carries on, so one run shows every
// failure. A test program ends with `return morfo_test::report();`, whose
// value is the process's exit status, which is what CTest reads.
//
// Include it after `import std;`: it uses the module's names and pulls in no
// header of its own, since mixing textual standard headers with `import std;`
// is what breaks.

namespace morfo_test {

inline int checks_run{};
inline int checks_failed{};

inline void record(bool passed, const char* file, int line, const char* text)
{
    ++checks_run;
    if (!passed) {
        ++checks_failed;
        std::println(std::cerr, "{}:{}: failed: {}", file, line, text);
    }
}

inline int report()
{
    if (checks_failed > 0) {
        std::println(std::cerr, "{} of {} checks failed", checks_failed, checks_run);
        return 1;
    }
    std::println("{} checks passed", checks_run);
    return 0;
}

} // namespace morfo_test

#define CHECK(condition) morfo_test::record(static_cast<bool>(condition), __FILE__, __LINE__, #condition)

#endif
