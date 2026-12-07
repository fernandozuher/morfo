"""with_char_at: docs/modules/strings.md."""

import random
import unittest

from morfo import with_char_at


class WithCharAt(unittest.TestCase):
    def test_indexed_by_code_point(self):
        self.assertEqual(with_char_at("héllo", 1, "e"), "hello")
        self.assertEqual(with_char_at("a😀b", 1, "x"), "axb")
        self.assertEqual(with_char_at("a😀b", 2, "y"), "a😀y")

    def test_a_combining_mark_is_a_code_point_of_its_own(self):
        decomposed = "éx"
        self.assertEqual(with_char_at(decomposed, 1, "!"), "e!x")

    def test_the_replacement_may_be_any_one_code_point(self):
        self.assertEqual(with_char_at("abc", 0, "😀"), "😀bc")
        self.assertEqual(with_char_at("abc", 1, "\x00"), "a\x00c")
        self.assertEqual(with_char_at("abc", 2, "\n"), "ab\n")
        self.assertEqual(with_char_at("abc", 1, "\udc80"), "a\udc80c")

    def test_the_first_and_the_last(self):
        self.assertEqual(with_char_at("abc", 0, "x"), "xbc")
        self.assertEqual(with_char_at("abc", 2, "x"), "abx")

    def test_a_single_character_string(self):
        self.assertEqual(with_char_at("a", 0, "b"), "b")

    def test_the_length_never_changes(self):
        generator = random.Random(20261109)
        alphabet = "aé😀́ \n\x00"
        for _ in range(300):
            n = generator.randrange(1, 30)
            s = "".join(generator.choice(alphabet) for _ in range(n))
            i = generator.randrange(n)
            c = generator.choice(alphabet)
            # A reference by a list of code points, not by slicing.
            codes = list(s)
            codes[i] = c
            expected = "".join(codes)
            with self.subTest(s=s, i=i, c=c):
                self.assertEqual(with_char_at(s, i, c), expected)
                self.assertEqual(len(with_char_at(s, i, c)), n)

    def test_a_negative_index_is_indexerror(self):
        for i in (-1, -3, -100):
            with self.subTest(i=i), self.assertRaises(IndexError):
                with_char_at("abc", i, "x")

    def test_past_the_end_is_indexerror(self):
        for s, i in (("abc", 3), ("abc", 4), ("", 0), ("a😀", 2)):
            with self.subTest(s=s, i=i), self.assertRaises(IndexError):
                with_char_at(s, i, "x")

    def test_anything_but_one_character_is_valueerror(self):
        for c in ("", "ab", "😀😀", "é"):
            with self.subTest(c=c), self.assertRaises(ValueError):
                with_char_at("abc", 0, c)

    def test_the_original_is_not_modified(self):
        original = "hello"
        result = with_char_at(original, 0, "j")
        self.assertEqual(original, "hello")
        self.assertEqual(result, "jello")

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            with_char_at(s="a", i=0, c="b")


if __name__ == "__main__":
    unittest.main()
