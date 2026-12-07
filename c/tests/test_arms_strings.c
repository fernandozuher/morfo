/* morfo/strings.h: count_substring, reverse and split_n. */
#include <stdint.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/strings.h"

static void test_count_substring() {
    static_assert(TYPE_IS(morfo_count_substring("a", "a"), size_t));
    CHECK(morfo_count_substring("aaa", "aa") == 1);
    CHECK(morfo_count_substring("aaaa", "aa") == 2);
    CHECK(morfo_count_substring("abcabc", "bc") == 2);
    CHECK(morfo_count_substring("abc", "") == 0);
    CHECK(morfo_count_substring("", "") == 0);
    CHECK(morfo_count_substring("", "a") == 0);
    CHECK(morfo_count_substring("ab", "abc") == 0);
    /* Concern "unit": bytes. "é" is two bytes in UTF-8. */
    CHECK(morfo_count_substring("\xc3\xa9\xc3\xa9", "\xc3") == 2);
    CHECK(morfo_count_substring("\xc3\xa9", "\xa9") == 1);
}

static void test_reverse() {
    char word[] = "abcd";
    /* Concern "C's shape": in place, returning `s`. */
    CHECK(morfo_reverse(word) == word);
    CHECK(strcmp(word, "dcba") == 0);
    char odd[] = "abc";
    CHECK(strcmp(morfo_reverse(odd), "cba") == 0);
    char one[] = "x";
    CHECK(strcmp(morfo_reverse(one), "x") == 0);
    char empty[] = "";
    CHECK(strcmp(morfo_reverse(empty), "") == 0);
    /* The terminator stays where it was, and what follows is not read. */
    char buffer[] = {'a', 'b', '\0', 'z'};
    morfo_reverse(buffer);
    CHECK(buffer[0] == 'b' && buffer[1] == 'a' && buffer[2] == '\0' && buffer[3] == 'z');
    /* Concern "unit" of reverse in C: a multi-byte character is torn. */
    char accented[] = "a\xc3\xa9";
    morfo_reverse(accented);
    CHECK(strcmp(accented, "\xa9\xc3" "a") == 0);
}

static void test_split_n() {
    char text[] = "a,b,c,d";
    char *parts[4] = {nullptr, nullptr, nullptr, nullptr};
    CHECK(morfo_split_n(text, ",", 2, parts) == 2);
    CHECK(strcmp(parts[0], "a") == 0);
    CHECK(strcmp(parts[1], "b,c,d") == 0);
    CHECK(parts[0] == text && parts[1] == text + 2);
    CHECK(parts[2] == nullptr);

    char whole[] = "x,y";
    char *one[1];
    CHECK(morfo_split_n(whole, ",", 1, one) == 1);
    CHECK(strcmp(one[0], "x,y") == 0);

    char empties[] = "a,,b";
    char *three[3];
    CHECK(morfo_split_n(empties, ",", 3, three) == 3);
    CHECK(strcmp(three[0], "a") == 0);
    CHECK(strcmp(three[1], "") == 0);
    CHECK(strcmp(three[2], "b") == 0);

    char few[] = "p,q";
    char *room[5];
    room[2] = (char *)&room[2];
    CHECK(morfo_split_n(few, ",", 5, room) == 2);
    /* "The slots of parts past the count are not touched." */
    CHECK(room[2] == (char *)&room[2]);

    char nothing[] = "";
    char *single[1];
    CHECK(morfo_split_n(nothing, ",", 3, single) == 1);
    CHECK(single[0] == nothing && single[0][0] == '\0');

    /* "Each is overwritten with '\0' bytes": every byte of the separator. */
    char wide[] = "a--b";
    char *pair[2];
    CHECK(morfo_split_n(wide, "--", 2, pair) == 2);
    CHECK(wide[1] == '\0' && wide[2] == '\0');
    CHECK(strcmp(pair[1], "b") == 0);

    /* Non-overlapping, left to right. */
    char repeat[] = "aaaaa";
    char *split[3];
    CHECK(morfo_split_n(repeat, "aa", 3, split) == 3);
    CHECK(strcmp(split[0], "") == 0);
    CHECK(strcmp(split[1], "") == 0);
    CHECK(strcmp(split[2], "a") == 0);

    /* An enormous n cannot be held against a buffer that holds the real
     * pieces, since only the real pieces are ever written. */
    char huge[] = "m;n";
    char *found[2];
    CHECK(morfo_split_n(huge, ";", SIZE_MAX, found) == 2);
    CHECK(strcmp(found[0], "m") == 0 && strcmp(found[1], "n") == 0);
}

int main() {
    test_count_substring();
    test_reverse();
    test_split_n();
    return morfo_test_report();
}
