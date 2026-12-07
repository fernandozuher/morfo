/* Instantiated once per type arm by test_arms_collections.c. */

static bool NAME(is_odd)(T x) { return (long long)x % 2 != 0; }
static bool NAME(is_even)(T x) { return (long long)x % 2 == 0; }
static bool NAME(is_one)(T x) { return x == (T)1; }
static bool NAME(same_parity)(T a, T b) { return (long long)a % 2 == (long long)b % 2; }
static int NAME(descending)(T a, T b) { return (a < b) - (a > b); }
static T NAME(half)(T x) { return (T)((long long)x / 2); }
static T NAME(plus_one)(T x) { return (T)(x + 1); }

static T *NAME(running_array);
static size_t NAME(running_index);
static T NAME(plus_previous)(T x) {
    const size_t i = NAME(running_index)++;
    return i == 0 ? x : (T)(NAME(running_array)[i - 1] + x);
}

static void NAME(count_arms)() {
    T values[] = {1, 2, 1, 3, 1};
    const T const_values[] = {1, 2, 1, 3, 1};
    T *p = values;
    const T *cp = const_values;
    static_assert(TYPE_IS(morfo_count(p, 5, (T)1), size_t));
    CHECK(morfo_count(p, 5, (T)1) == 3);
    CHECK(morfo_count(cp, 5, (T)1) == 3);
    CHECK(morfo_count(p, 5, (T)9) == 0);
    CHECK(morfo_count(p, 0, (T)1) == 0);
    CHECK_EQ_ARRAY(values, const_values, 5);

    CHECK(morfo_count_if(p, 5, NAME(is_odd)) == 4);
    CHECK(morfo_count_if(cp, 5, NAME(is_odd)) == 4);
    CHECK(morfo_count_if(p, 0, NAME(is_odd)) == 0);
    CHECK_EQ_ARRAY(values, const_values, 5);
}

static void NAME(prefix_arms)() {
    T values[] = {1, 1, 2, 1};
    const T const_values[] = {1, 1, 2, 1};
    const T all_ones[] = {1, 1, 1};
    T *p = values;
    const T *cp = const_values;
    CHECK(morfo_take_while(p, 4, NAME(is_one)) == 2);
    CHECK(morfo_take_while(cp, 4, NAME(is_one)) == 2);
    CHECK(morfo_drop_while(p, 4, NAME(is_one)) == 2);
    CHECK(morfo_drop_while(cp, 4, NAME(is_one)) == 2);
    CHECK(morfo_take_while(all_ones, 3, NAME(is_one)) == 3);
    CHECK(morfo_drop_while(all_ones, 3, NAME(is_one)) == 3);
    CHECK(morfo_take_while(p, 0, NAME(is_one)) == 0);
    CHECK(morfo_drop_while(p, 0, NAME(is_one)) == 0);
    CHECK_EQ_ARRAY(values, const_values, 4);
}

static void NAME(is_sorted_arms)() {
    T sorted[] = {1, 2, 2, 3};
    const T const_sorted[] = {1, 2, 2, 3};
    const T unsorted[] = {2, 1};
    T *p = sorted;
    const T *cp = const_sorted;
    static_assert(TYPE_IS(morfo_is_sorted(p, 4), bool));
    CHECK(morfo_is_sorted(p, 4));
    CHECK(morfo_is_sorted(cp, 4));
    CHECK(!morfo_is_sorted(unsorted, 2));
    CHECK(morfo_is_sorted(p, 0));
    CHECK(morfo_is_sorted(p, 1));

    T descending[] = {3, 2, 2, 1};
    const T const_descending[] = {3, 2, 2, 1};
    T *q = descending;
    const T *cq = const_descending;
    CHECK(morfo_is_sorted_by(q, 4, NAME(descending)));
    CHECK(morfo_is_sorted_by(cq, 4, NAME(descending)));
    CHECK(!morfo_is_sorted_by(p, 4, NAME(descending)));
    CHECK(morfo_is_sorted_by(p, 0, NAME(descending)));
    CHECK(morfo_is_sorted_by(p, 1, NAME(descending)));
    CHECK_EQ_ARRAY(sorted, const_sorted, 4);
    CHECK_EQ_ARRAY(descending, const_descending, 4);
}

static void NAME(chunk_by_arms)() {
    T values[] = {3, 1, 4, 1, 5, 9, 2, 6};
    const T const_values[] = {3, 1, 4, 1, 5, 9, 2, 6};
    T *p = values;
    const T *cp = const_values;
    size_t starts[8] = {99, 99, 99, 99, 99, 99, 99, 99};
    const size_t expected[8] = {0, 2, 3, 6, 99, 99, 99, 99};
    CHECK(morfo_chunk_by(p, 8, NAME(same_parity), starts) == 4);
    CHECK_EQ_ARRAY(starts, expected, 8);

    size_t const_starts[8];
    CHECK(morfo_chunk_by(cp, 8, NAME(same_parity), const_starts) == 4);
    CHECK_EQ_ARRAY(const_starts, expected, 4);

    size_t untouched = 99;
    CHECK(morfo_chunk_by(p, 0, NAME(same_parity), &untouched) == 0);
    CHECK(untouched == 99);
    CHECK(morfo_chunk_by(p, 1, NAME(same_parity), &untouched) == 1);
    CHECK(untouched == 0);
    CHECK_EQ_ARRAY(values, const_values, 8);
}

static void NAME(in_place_arms)() {
    T partitioned[] = {1, 2, 3, 4, 5, 6};
    CHECK(morfo_partition(partitioned, 6, NAME(is_even)) == 3);
    CHECK_EQ_ARRAY(partitioned, ((T[]){2, 4, 6, 1, 3, 5}), 6);
    CHECK(morfo_partition(partitioned, 0, NAME(is_even)) == 0);

    T rotated[] = {1, 2, 3, 4};
    morfo_rotate(rotated, 4, 1);
    CHECK_EQ_ARRAY(rotated, ((T[]){2, 3, 4, 1}), 4);
    morfo_rotate(rotated, 4, -1);
    CHECK_EQ_ARRAY(rotated, ((T[]){1, 2, 3, 4}), 4);
    morfo_rotate(rotated, 4, 5);
    CHECK_EQ_ARRAY(rotated, ((T[]){2, 3, 4, 1}), 4);
    morfo_rotate(rotated, 4, -5);
    CHECK_EQ_ARRAY(rotated, ((T[]){1, 2, 3, 4}), 4);
    morfo_rotate(rotated, 4, 4);
    CHECK_EQ_ARRAY(rotated, ((T[]){1, 2, 3, 4}), 4);
    morfo_rotate(rotated, 1, 7);
    morfo_rotate(rotated, 0, 7);
    CHECK_EQ_ARRAY(rotated, ((T[]){1, 2, 3, 4}), 4);
    /* PTRDIFF_MAX is 3 modulo 4; PTRDIFF_MIN is 0 modulo 4. */
    morfo_rotate(rotated, 4, PTRDIFF_MAX);
    CHECK_EQ_ARRAY(rotated, ((T[]){4, 1, 2, 3}), 4);
    morfo_rotate(rotated, 4, PTRDIFF_MIN);
    CHECK_EQ_ARRAY(rotated, ((T[]){4, 1, 2, 3}), 4);

    T transformed[] = {1, 2, 3};
    static_assert(TYPE_IS(morfo_transform(transformed, 3, NAME(plus_one)), T *));
    CHECK(morfo_transform(transformed, 3, NAME(plus_one)) == transformed);
    CHECK_EQ_ARRAY(transformed, ((T[]){2, 3, 4}), 3);
    CHECK(morfo_transform(transformed, 0, NAME(plus_one)) == transformed);
    CHECK_EQ_ARRAY(transformed, ((T[]){2, 3, 4}), 3);
    /* Concern "order": a function reading the array sees what it wrote. */
    T prefix_sums[] = {1, 2, 3};
    NAME(running_array) = prefix_sums;
    NAME(running_index) = 0;
    morfo_transform(prefix_sums, 3, NAME(plus_previous));
    CHECK_EQ_ARRAY(prefix_sums, ((T[]){1, 3, 6}), 3);

    T keyed[] = {2, 3, 5, 4, 1, 0};
    CHECK(morfo_unique_by(keyed, 6, NAME(half)) == 3);
    CHECK_EQ_ARRAY(keyed, ((T[]){2, 5, 1}), 3);
    CHECK(morfo_unique_by(keyed, 0, NAME(half)) == 0);
}

static void NAME(random_arms)() {
    T values[] = {1, 2, 3, 4, 5, 6};
    const T const_values[] = {1, 2, 3, 4, 5, 6};
    T *p = values;
    const T *cp = const_values;

    T chosen = morfo_choice(p, 6);
    static_assert(TYPE_IS(morfo_choice(p, 6), T));
    static_assert(TYPE_IS(morfo_choice(cp, 6), T));
    CHECK(chosen >= (T)1 && chosen <= (T)6);
    chosen = morfo_choice(cp, 6);
    CHECK(chosen >= (T)1 && chosen <= (T)6);
    CHECK(morfo_choice(cp + 3, 1) == (T)4);
    CHECK_EQ_ARRAY(values, const_values, 6);

    T shuffled[6];
    memcpy(shuffled, values, sizeof shuffled);
    morfo_shuffle(shuffled, 6);
    int seen[7] = {0};
    for (size_t i = 0; i < 6; i++) {
        seen[(int)shuffled[i]]++;
    }
    for (int value = 1; value <= 6; value++) {
        CHECK(seen[value] == 1);
    }
    T one = 3;
    morfo_shuffle(&one, 1);
    CHECK(one == (T)3);
    morfo_shuffle(&one, 0);
    CHECK(one == (T)3);

    T sample[6] = {0, 0, 0, 0, 0, 0};
    morfo_sample(p, 6, sample, 3);
    for (size_t i = 0; i < 3; i++) {
        CHECK(sample[i] >= (T)1 && sample[i] <= (T)6);
    }
    /* Concern "the sample's own order": input order in C. */
    CHECK(sample[0] < sample[1] && sample[1] < sample[2]);
    CHECK(sample[3] == (T)0);
    morfo_sample(cp, 6, sample, 6);
    CHECK_EQ_ARRAY(sample, const_values, 6);
    T untouched = 77;
    morfo_sample(cp, 6, &untouched, 0);
    CHECK(untouched == (T)77);
    morfo_sample(cp, 0, &untouched, 0);
    CHECK(untouched == (T)77);
    CHECK_EQ_ARRAY(values, const_values, 6);
}

static void NAME(counter_arms)() {
    typedef MORFO_ARMS_CAT(morfo_counter_entry, SUFFIX) entry;
    T values[] = {3, 1, 3, 2, 3, 1};
    const T const_values[] = {3, 1, 3, 2, 3, 1};
    T *p = values;
    const T *cp = const_values;
    static_assert(TYPE_IS(morfo_counter(p, 6, (size_t *)nullptr), entry *));

    size_t len = 99;
    entry *counts = morfo_counter(p, 6, &len);
    CHECK(len == 3);
    CHECK(counts[0].value == (T)1 && counts[0].count == 2);
    CHECK(counts[1].value == (T)2 && counts[1].count == 1);
    CHECK(counts[2].value == (T)3 && counts[2].count == 3);
    CHECK_EQ_ARRAY(values, const_values, 6);

    const entry *const_counts = counts;
    CHECK(morfo_counter_get(counts, len, (T)1) == 2);
    CHECK(morfo_counter_get(const_counts, len, (T)3) == 3);
    CHECK(morfo_counter_get(const_counts, len, (T)2) == 1);
    CHECK(morfo_counter_get(counts, len, (T)0) == 0);
    CHECK(morfo_counter_get(counts, len, (T)4) == 0);
    CHECK(morfo_counter_get(counts, 0, (T)1) == 0);
    free(counts);

    counts = morfo_counter(cp, 6, &len);
    CHECK(len == 3);
    free(counts);

    len = 99;
    CHECK(morfo_counter(p, 0, &len) == nullptr);
    CHECK(len == 0);
}

#ifndef IS_CHAR
static void NAME(number_arms)() {
    T adjacent[] = {1, 1, 2, 2, 1};
    CHECK(morfo_unique(adjacent, 5) == 3);
    CHECK_EQ_ARRAY(adjacent, ((T[]){1, 2, 1}), 3);
    CHECK(morfo_unique(adjacent, 0) == 0);

    T repeats[] = {1, 2, 1, 1, 3};
    CHECK(morfo_distinct(repeats, 5) == 3);
    CHECK_EQ_ARRAY(repeats, ((T[]){1, 2, 3}), 3);
    CHECK(morfo_distinct(repeats, 0) == 0);
    CHECK(morfo_distinct(repeats, 1) == 1);

    T unsorted[] = {3, 1, 2};
    morfo_sort(unsorted, 3);
    CHECK_EQ_ARRAY(unsorted, ((T[]){1, 2, 3}), 3);
    morfo_sort(unsorted, 0);

    static_assert(TYPE_IS(morfo_nth_element((T *)nullptr, 1, 0), T));
    for (size_t k = 0; k < 5; k++) {
        T selection[] = {5, 1, 4, 2, 3};
        CHECK(morfo_nth_element(selection, 5, k) == (T)(k + 1));
        CHECK(selection[k] == (T)(k + 1));
        for (size_t i = 0; i < k; i++) {
            CHECK(selection[i] <= selection[k]);
        }
        for (size_t i = k + 1; i < 5; i++) {
            CHECK(selection[i] >= selection[k]);
        }
    }

    T population[] = {5, 1, 4, 2, 3};
    const T const_population[] = {5, 1, 4, 2, 3};
    T *p = population;
    const T *cp = const_population;
    T out[6] = {99, 99, 99, 99, 99, 99};
    CHECK(morfo_smallest(p, 5, 2, out) == 2);
    CHECK_EQ_ARRAY(out, ((T[]){1, 2, 99}), 3);
    CHECK(morfo_smallest(cp, 5, 5, out) == 5);
    CHECK_EQ_ARRAY(out, ((T[]){1, 2, 3, 4, 5, 99}), 6);
    CHECK(morfo_smallest(cp, 5, 9, out) == 5);
    CHECK_EQ_ARRAY(out, ((T[]){1, 2, 3, 4, 5, 99}), 6);
    CHECK(morfo_smallest(cp, 5, 0, out) == 0);
    CHECK(morfo_smallest(cp, 0, 3, out) == 0);
    CHECK(morfo_largest(p, 5, 2, out) == 2);
    CHECK_EQ_ARRAY(out, ((T[]){5, 4}), 2);
    CHECK(morfo_largest(cp, 5, 5, out) == 5);
    CHECK_EQ_ARRAY(out, ((T[]){5, 4, 3, 2, 1, 99}), 6);
    CHECK(morfo_largest(cp, 5, 9, out) == 5);
    CHECK_EQ_ARRAY(out, ((T[]){5, 4, 3, 2, 1, 99}), 6);
    CHECK(morfo_largest(cp, 5, 0, out) == 0);
    CHECK(morfo_largest(cp, 0, 3, out) == 0);
    /* Concern "the input": the selection runs on a copy. */
    CHECK_EQ_ARRAY(population, const_population, 5);

    T left[] = {1, 4, 6};
    T right[] = {2, 3, 5};
    const T const_left[] = {1, 4, 6};
    const T const_right[] = {2, 3, 5};
    T *a = left;
    T *b = right;
    const T *ca = const_left;
    const T *cb = const_right;
    T merged[7] = {99, 99, 99, 99, 99, 99, 99};
    CHECK(morfo_merge(a, 3, b, 3, merged) == 6);
    CHECK_EQ_ARRAY(merged, ((T[]){1, 2, 3, 4, 5, 6, 99}), 7);
    CHECK(morfo_merge(ca, 3, cb, 3, merged) == 6);
    CHECK_EQ_ARRAY(merged, ((T[]){1, 2, 3, 4, 5, 6, 99}), 7);
    CHECK(morfo_merge(ca, 3, cb, 0, merged) == 3);
    CHECK_EQ_ARRAY(merged, ((T[]){1, 4, 6}), 3);
    CHECK(morfo_merge(ca, 0, cb, 3, merged) == 3);
    CHECK_EQ_ARRAY(merged, ((T[]){2, 3, 5}), 3);
    CHECK(morfo_merge(ca, 0, cb, 0, merged) == 0);
    CHECK_EQ_ARRAY(left, const_left, 3);
    CHECK_EQ_ARRAY(right, const_right, 3);
}
#endif

static void NAME(arm)() {
    NAME(count_arms)();
    NAME(prefix_arms)();
    NAME(is_sorted_arms)();
    NAME(chunk_by_arms)();
    NAME(in_place_arms)();
    NAME(random_arms)();
    NAME(counter_arms)();
#ifndef IS_CHAR
    NAME(number_arms)();
#endif
}
