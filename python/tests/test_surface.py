"""The public surface held against the tests: every name in morfo.__all__ is
exercised somewhere, and the signatures the docs name take the arguments they say."""

import inspect
import pathlib
import re
import typing
import unittest

import morfo

PUBLIC = {
    "binary_search", "count_if", "distinct", "group_by", "minmax", "mismatch", "nth_element",
    "or_if_falsy", "or_if_none", "read", "readln", "reduce_many", "search", "sign", "skip_input",
    "skip_input_ln", "trailing_zeros", "unique_by", "with_char_at",
}
HERE = pathlib.Path(__file__).resolve().parent


class Surface(unittest.TestCase):
    def test_all_is_the_list_of_nineteen(self):
        self.assertEqual(set(morfo.__all__), PUBLIC)
        self.assertEqual(len(morfo.__all__), len(set(morfo.__all__)))

    def test_every_public_name_is_callable(self):
        for name in morfo.__all__:
            with self.subTest(name):
                self.assertTrue(callable(getattr(morfo, name)))

    def test_every_public_name_is_tested_in_a_file_of_its_own_kind(self):
        sources = "".join(
            path.read_text(encoding="utf-8")
            for path in sorted(HERE.glob("test_*.py"))
            if path.name != "test_surface.py"
        )
        for name in morfo.__all__:
            with self.subTest(name):
                self.assertRegex(sources, rf"\b{re.escape(name)}\(")

    def test_the_readers_take_the_parameters_the_doc_names(self):
        self.assertEqual(list(inspect.signature(morfo.read).parameters), ["cast", "n"])
        self.assertEqual(list(inspect.signature(morfo.readln).parameters), ["cast", "container"])
        self.assertEqual(list(inspect.signature(morfo.skip_input).parameters), ["n"])
        self.assertEqual(list(inspect.signature(morfo.skip_input_ln).parameters), [])
        self.assertIsNone(inspect.signature(morfo.read).parameters["n"].default)
        self.assertIsNone(inspect.signature(morfo.readln).parameters["container"].default)
        self.assertEqual(inspect.signature(morfo.skip_input).parameters["n"].default, 1)

    def test_every_function_says_what_it_takes_and_returns(self):
        # What a type checker reads from the installed package: an annotated
        # signature, or overloads that are.
        for name in morfo.__all__:
            function = getattr(morfo, name)
            signatures = typing.get_overloads(function) or [function]
            for signature in signatures:
                with self.subTest(name, signature=signature):
                    parameters = inspect.signature(signature).parameters.values()
                    self.assertIn("return", signature.__annotations__)
                    for parameter in parameters:
                        self.assertIsNot(parameter.annotation, inspect.Parameter.empty)

    def test_the_overloads_take_what_the_function_takes(self):
        # An overload is checked against the call, not against the function:
        # one that named a parameter differently would type a call that fails.
        for function in (morfo.read, morfo.readln):
            names = list(inspect.signature(function).parameters)
            for signature in typing.get_overloads(function):
                with self.subTest(function.__name__, signature=signature):
                    self.assertEqual(list(inspect.signature(signature).parameters), names)

    def test_reduce_many_is_typed_from_two_folds_to_eight(self):
        typed = sorted(
            len(typing.get_type_hints(signature)["return"].__args__)
            for signature in typing.get_overloads(morfo.reduce_many)
            if typing.get_type_hints(signature)["return"] is not tuple
        )
        self.assertEqual(typed, [2, 3, 4, 5, 6, 7, 8])

    def test_coalescing_is_variadic(self):
        for function in (morfo.or_if_falsy, morfo.or_if_none):
            kinds = [p.kind for p in inspect.signature(function).parameters.values()]
            self.assertEqual(kinds, [inspect.Parameter.VAR_POSITIONAL])


if __name__ == "__main__":
    unittest.main()
