"""Runs every doctest in the package.

`python -m doctest morfo/*.py` cannot do this: it imports each file as a
top-level module, which the ones using relative imports are not. Loading them
through the package keeps the doctests a part of `unittest discover`.
"""

import doctest
import importlib
import pkgutil

import morfo


def load_tests(loader, tests, ignore):
    for module in pkgutil.iter_modules(morfo.__path__):
        tests.addTests(doctest.DocTestSuite(importlib.import_module(f"morfo.{module.name}")))
    return tests
