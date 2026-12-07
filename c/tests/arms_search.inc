/* Instantiated once per type arm by test_arms_search.c. */

static void NAME(bound_arms)() {
    T sorted[] = {1, 2, 2, 4};
    const T const_sorted[] = {1, 2, 2, 4};
    T *p = sorted;
    const T *cp = const_sorted;

    static_assert(TYPE_IS(morfo_lower_bound(p, 4, (T)2), size_t));
    CHECK(morfo_lower_bound(p, 4, (T)2) == 1);
    CHECK(morfo_lower_bound(cp, 4, (T)2) == 1);
    CHECK(morfo_lower_bound(p, 4, (T)0) == 0);
    CHECK(morfo_lower_bound(p, 4, (T)3) == 3);
    CHECK(morfo_lower_bound(p, 4, (T)5) == 4);
    CHECK(morfo_lower_bound(p, 0, (T)2) == 0);

    CHECK(morfo_upper_bound(p, 4, (T)2) == 3);
    CHECK(morfo_upper_bound(cp, 4, (T)2) == 3);
    CHECK(morfo_upper_bound(p, 4, (T)0) == 0);
    CHECK(morfo_upper_bound(p, 4, (T)4) == 4);
    CHECK(morfo_upper_bound(p, 4, (T)5) == 4);
    CHECK(morfo_upper_bound(p, 0, (T)2) == 0);

    static_assert(TYPE_IS(morfo_binary_search(p, 4, (T)2), bool));
    CHECK(morfo_binary_search(p, 4, (T)2));
    CHECK(morfo_binary_search(cp, 4, (T)4));
    CHECK(!morfo_binary_search(cp, 4, (T)3));
    CHECK(!morfo_binary_search(cp, 4, (T)9));
    CHECK(!morfo_binary_search(p, 0, (T)2));
    CHECK_EQ_ARRAY(sorted, const_sorted, 4);
}

static void NAME(scan_arms)() {
    T values[] = {1, 2, 3, 1, 2};
    const T const_values[] = {1, 2, 3, 1, 2};
    const T first[] = {1, 2};
    const T middle[] = {2, 3};
    const T last[] = {3, 1, 2};
    const T absent[] = {9};
    const T longer[] = {1, 2, 3, 1, 2, 3};
    T *p = values;
    const T *cp = const_values;

    static_assert(TYPE_IS(morfo_search(p, 5, first, 2), size_t));
    CHECK(morfo_search(p, 5, first, 2) == 0);
    CHECK(morfo_search(cp, 5, middle, 2) == 1);
    CHECK(morfo_search(cp, 5, last, 3) == 2);
    CHECK(morfo_search(cp, 5, absent, 1) == 5);
    CHECK(morfo_search(cp, 5, first, 0) == 0);
    CHECK(morfo_search(cp, 5, longer, 6) == 5);
    CHECK(morfo_search(cp, 0, first, 0) == 0);
    CHECK(morfo_search(cp, 0, first, 2) == 0);

    T other[] = {1, 2, 4};
    const T const_other[] = {1, 2, 4};
    T *q = other;
    const T *cq = const_other;
    static_assert(TYPE_IS(morfo_mismatch(p, 3, q, 3), size_t));
    CHECK(morfo_mismatch(p, 3, q, 3) == 2);
    CHECK(morfo_mismatch(cp, 3, cq, 3) == 2);
    CHECK(morfo_mismatch(cp, 2, cq, 2) == 2);
    CHECK(morfo_mismatch(cp, 2, cq, 3) == 2);
    CHECK(morfo_mismatch(cp, 3, cq, 2) == 2);
    CHECK(morfo_mismatch(cp, 0, cq, 3) == 0);
    CHECK(morfo_mismatch(cp, 3, cq, 0) == 0);
    CHECK_EQ_ARRAY(values, const_values, 5);
    CHECK_EQ_ARRAY(other, const_other, 3);
}

static void NAME(arm)() {
    NAME(bound_arms)();
    NAME(scan_arms)();
}
