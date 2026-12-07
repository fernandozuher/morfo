/* Instantiated once per type arm by test_arms_math.c. */

static int NAME(ascending)(T a, T b) { return (a > b) - (a < b); }

static void NAME(by_arms)() {
    T values[] = {1, 3, 2};
    const T const_values[] = {2, 3, 1};
    T *p = values;
    const T *cp = const_values;
    static_assert(TYPE_IS(morfo_max_by(p, 3, NAME(ascending)), T));
    static_assert(TYPE_IS(morfo_min_by(cp, 3, NAME(ascending)), T));
    CHECK(morfo_max_by(p, 3, NAME(ascending)) == (T)3);
    CHECK(morfo_max_by(cp, 3, NAME(ascending)) == (T)3);
    CHECK(morfo_min_by(p, 3, NAME(ascending)) == (T)1);
    CHECK(morfo_min_by(cp, 3, NAME(ascending)) == (T)1);
    CHECK(morfo_max_by(p, 1, NAME(ascending)) == (T)1);
    CHECK(morfo_min_by(p + 1, 1, NAME(ascending)) == (T)3);
    CHECK_EQ_ARRAY(values, ((T[]){1, 3, 2}), 3);
}

#ifndef IS_CHAR
static T NAME(max_of_k)(const T *a, int k) {
    switch (k) {
    case 2: return morfo_max_of(a[0], a[1]);
    case 3: return morfo_max_of(a[0], a[1], a[2]);
    case 4: return morfo_max_of(a[0], a[1], a[2], a[3]);
    case 5: return morfo_max_of(a[0], a[1], a[2], a[3], a[4]);
    case 6: return morfo_max_of(a[0], a[1], a[2], a[3], a[4], a[5]);
    case 7: return morfo_max_of(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    default: return morfo_max_of(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
    }
}

static T NAME(min_of_k)(const T *a, int k) {
    switch (k) {
    case 2: return morfo_min_of(a[0], a[1]);
    case 3: return morfo_min_of(a[0], a[1], a[2]);
    case 4: return morfo_min_of(a[0], a[1], a[2], a[3]);
    case 5: return morfo_min_of(a[0], a[1], a[2], a[3], a[4]);
    case 6: return morfo_min_of(a[0], a[1], a[2], a[3], a[4], a[5]);
    case 7: return morfo_min_of(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    default: return morfo_min_of(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
    }
}

static void NAME(scalar_arms)() {
    T one = 1;
    static_assert(TYPE_IS(morfo_max_of(one, one), T));
    static_assert(TYPE_IS(morfo_min_of(one, one), T));
    static_assert(TYPE_IS(morfo_max_of(one, one, one, one, one, one, one, one), T));
    /* Every arity against every position of the extreme, not only the last. */
    for (int k = 2; k <= 8; k++) {
        for (int hot = 0; hot < k; hot++) {
            T low_field[8];
            T high_field[8];
            for (int i = 0; i < 8; i++) {
                low_field[i] = (T)1;
                high_field[i] = (T)5;
            }
            low_field[hot] = (T)5;
            high_field[hot] = (T)1;
            CHECK(NAME(max_of_k)(low_field, k) == (T)5);
            CHECK(NAME(min_of_k)(high_field, k) == (T)1);
        }
    }
}

static void NAME(fold_arms)() {
    typedef MORFO_ARMS_CAT(morfo_minmax, SUFFIX) range;
    T values[] = {2, 3, 1};
    const T const_values[] = {1, 3, 2};
    T *p = values;
    const T *cp = const_values;

    static_assert(TYPE_IS(morfo_max(p, 3), T));
    static_assert(TYPE_IS(morfo_min(cp, 3), T));
    static_assert(TYPE_IS(morfo_minmax(p, 3), range));
    CHECK(morfo_max(p, 3) == (T)3);
    CHECK(morfo_max(cp, 3) == (T)3);
    CHECK(morfo_max(p, 1) == (T)2);
    CHECK(morfo_min(p, 3) == (T)1);
    CHECK(morfo_min(cp, 3) == (T)1);
    CHECK(morfo_min(p, 1) == (T)2);

    range r = morfo_minmax(p, 3);
    CHECK(r.min == (T)1 && r.max == (T)3);
    r = morfo_minmax(cp, 3);
    CHECK(r.min == (T)1 && r.max == (T)3);
    r = morfo_minmax(p, 1);
    CHECK(r.min == (T)2 && r.max == (T)2);
    CHECK_EQ_ARRAY(values, ((T[]){2, 3, 1}), 3);
}

static void NAME(sum_arms)() {
    T values[] = {1, 2, 3};
    const T const_values[] = {4, 5, 6};
    T *p = values;
    const T *cp = const_values;
    static_assert(TYPE_IS(morfo_sum(p, 3), SUM_RESULT));
    static_assert(TYPE_IS(morfo_sum(cp, 3), SUM_RESULT));
    CHECK(morfo_sum(p, 3) == (SUM_RESULT)6);
    CHECK(morfo_sum(cp, 3) == (SUM_RESULT)15);
    CHECK(morfo_sum(p, 0) == (SUM_RESULT)0);
    CHECK_EQ_ARRAY(values, ((T[]){1, 2, 3}), 3);
}
#endif

static void NAME(arm)() {
    NAME(by_arms)();
#ifndef IS_CHAR
    NAME(scalar_arms)();
    NAME(fold_arms)();
    NAME(sum_arms)();
#endif
}
