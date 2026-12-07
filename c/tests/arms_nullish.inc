/* Instantiated once per arm by test_arms_nullish.c. */

typedef T NAME(argument);

static RET NAME(or_k)(const NAME(argument) *a, int k) {
    switch (k) {
    case 2: return morfo_or_if_falsy(a[0], a[1]);
    case 3: return morfo_or_if_falsy(a[0], a[1], a[2]);
    case 4: return morfo_or_if_falsy(a[0], a[1], a[2], a[3]);
    case 5: return morfo_or_if_falsy(a[0], a[1], a[2], a[3], a[4]);
    case 6: return morfo_or_if_falsy(a[0], a[1], a[2], a[3], a[4], a[5]);
    case 7: return morfo_or_if_falsy(a[0], a[1], a[2], a[3], a[4], a[5], a[6]);
    default: return morfo_or_if_falsy(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
    }
}

static void NAME(arm)() {
    T v = OFF;
    static_assert(TYPE_IS(morfo_or_if_falsy(v, v), RET));
    static_assert(TYPE_IS(morfo_or_if_falsy(v, v, v, v, v, v, v, v), RET));
    for (int k = 2; k <= 8; k++) {
        T args[8];
        for (int i = 0; i < 8; i++) {
            args[i] = OFF;
        }
        CHECK(NAME(or_k)(args, k) == OFF);
        for (int hot = 0; hot < k; hot++) {
            args[hot] = ON(hot);
            CHECK(NAME(or_k)(args, k) == ON(hot));
            args[hot] = OFF;
        }
        for (int i = 0; i < k; i++) {
            args[i] = ON(i);
        }
        CHECK(NAME(or_k)(args, k) == ON(0));
    }
}
