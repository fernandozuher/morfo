/*
 * Which elements a function reads, without a comparator to count: a read of a
 * protected page faults, a handler counts it and opens the page. A function
 * that reads past a settled answer shows a fault, and a binary search over
 * billions of elements can be counted page by page, because the region is
 * address space and not memory: only the pages touched are ever backed.
 *
 * mmap and its flags are not in the POSIX level the suite compiles at.
 */
#define _DARWIN_C_SOURCE
#define _GNU_SOURCE
#define _DEFAULT_SOURCE

#include <signal.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

#include "morfo_test.h"

#include "morfo/collections.h"
#include "morfo/gcd.h"
#include "morfo/is_sorted.h"
#include "morfo/lcm.h"
#include "morfo/search.h"

static char *region;
static size_t region_bytes;
static size_t page_bytes;
static volatile sig_atomic_t faults;

static void on_fault(int signal_number, siginfo_t *info, void *context) {
    (void)context;
    char *address = info->si_addr;
    if (address < region || address >= region + region_bytes) {
        sigaction(signal_number, &(struct sigaction){.sa_handler = SIG_DFL}, nullptr);
        return;
    }
    char *page = region + ((size_t)(address - region) / page_bytes) * page_bytes;
    mprotect(page, page_bytes, PROT_READ | PROT_WRITE);
    faults = faults + 1;
}

static void install_handler() {
    struct sigaction action = {0};
    action.sa_sigaction = on_fault;
    action.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &action, nullptr);
    sigaction(SIGBUS, &action, nullptr);
}

static bool map_region(size_t bytes, int protection) {
    if (region != nullptr) {
        munmap(region, region_bytes);
    }
    void *mapped = mmap(nullptr, bytes, protection, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (mapped == MAP_FAILED) {
        region = nullptr;
        return false;
    }
    region = mapped;
    region_bytes = bytes;
    return true;
}

/* A sparse array of zeros: sorted, so every search on it is a valid call. */
static bool reset_zero_pages(size_t bytes) {
    faults = 0;
    return map_region(bytes, PROT_NONE);
}

static unsigned floor_log2(unsigned long long n) {
    unsigned bits = 0;
    while (n > 1) {
        n >>= 1;
        bits++;
    }
    return bits;
}

/*
 * Concern "cost" of lower_bound and upper_bound and of binary_search: O(log n)
 * comparisons. One read per comparison means at most this many new pages.
 * Sizes above 2^32 also catch an index or a midpoint held in a 32-bit type.
 */
static void test_binary_search_family() {
    const size_t bytes = (size_t)1 << 33;

    if (!reset_zero_pages(bytes)) {
        fprintf(stderr, "skipped: no 8 GiB of address space\n");
        return;
    }
    const size_t bound = floor_log2(bytes) + 2;
    const char *chars = region;
    CHECK(morfo_lower_bound(chars, bytes, (char)1) == bytes);
    CHECK(faults > 0 && (size_t)faults <= bound);

    reset_zero_pages(bytes);
    chars = region;
    CHECK(morfo_upper_bound(chars, bytes, (char)0) == bytes);
    CHECK(faults > 0 && (size_t)faults <= bound);

    reset_zero_pages(bytes);
    chars = region;
    CHECK(morfo_lower_bound(chars, bytes, (char)0) == 0);
    CHECK((size_t)faults <= bound);

    reset_zero_pages(bytes);
    chars = region;
    CHECK(morfo_binary_search(chars, bytes, (char)0));
    CHECK((size_t)faults <= bound);

    reset_zero_pages(bytes);
    chars = region;
    CHECK(!morfo_binary_search(chars, bytes, (char)1));
    CHECK((size_t)faults <= bound);

    const size_t ints = bytes / sizeof(int);
    reset_zero_pages(bytes);
    const int *numbers = (const int *)(const void *)region;
    CHECK(morfo_lower_bound(numbers, ints, 1) == ints);
    CHECK((size_t)faults <= bound);

    reset_zero_pages(bytes);
    numbers = (const int *)(const void *)region;
    CHECK(morfo_upper_bound(numbers, ints, 0) == ints);
    CHECK((size_t)faults <= bound);

    const size_t doubles = bytes / sizeof(double);
    reset_zero_pages(bytes);
    const double *reals = (const double *)(const void *)region;
    CHECK(morfo_lower_bound(reals, doubles, 1.0) == doubles);
    CHECK((size_t)faults <= bound);

    /* "O(log len), the same binary search morfo_lower_bound runs". */
    const size_t entries = bytes / sizeof(morfo_counter_entry_int);
    reset_zero_pages(bytes);
    const morfo_counter_entry_int *counts = (const morfo_counter_entry_int *)(const void *)region;
    CHECK(morfo_counter_get(counts, entries, 1) == 0);
    CHECK((size_t)faults <= bound);
}

/* A claimed length running into a protected page: only what the contract
 * says is read may be read. */
static void *writable_then_guard(size_t count, size_t element) {
    map_region(2 * page_bytes, PROT_READ | PROT_WRITE);
    mprotect(region + page_bytes, page_bytes, PROT_NONE);
    faults = 0;
    return region + page_bytes - count * element;
}

static void test_early_exits() {
    /* "Stops reading at the first prefix whose gcd is 1". */
    int *a = writable_then_guard(2, sizeof(int));
    a[0] = 3;
    a[1] = 4;
    CHECK(morfo_gcd(a, 1000) == 1);
    CHECK(faults == 0);

    /* "any 0 makes the result 0", stopped where the answer is settled. */
    a = writable_then_guard(1, sizeof(int));
    a[0] = 0;
    CHECK(morfo_lcm(a, 1000) == 0);
    CHECK(faults == 0);

    /* "early exit at the first pair out of order". */
    a = writable_then_guard(2, sizeof(int));
    a[0] = 2;
    a[1] = 1;
    CHECK(!morfo_is_sorted(a, 1000));
    CHECK(faults == 0);

    int *b = writable_then_guard(2, sizeof(int));
    b[0] = 1;
    b[1] = 2;
    int other[] = {1, 3, 5};
    CHECK(morfo_mismatch(b, 1000, other, 3) == 1);
    CHECK(faults == 0);

    int *c = writable_then_guard(2, sizeof(int));
    c[0] = 1;
    c[1] = 3;
    int pattern[] = {1};
    CHECK(morfo_search(c, 1000, pattern, 1) == 0);
    CHECK(faults == 0);
}

int main() {
    page_bytes = (size_t)sysconf(_SC_PAGESIZE);
    install_handler();
    test_early_exits();
    test_binary_search_family();
    return morfo_test_report();
}
