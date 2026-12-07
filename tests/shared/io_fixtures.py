"""
The input-and-output fixtures: text on a pipe, and what a program must make of it.

Each fixture is (name, stdin bytes, program, expected output lines). A program is
a list of operations, each a small driver in the port runs and prints one line:

    int  long  float  str          one value
    ints:N                         read N values at once
    ln_ints  ln_strs               the values on one line
    skip  skip_n:N  skip_ln        discard

`!` as the last expected line means the operation there must fail, the way the
port fails: a raised error, a panic, or (in C) an exit with a failure status.
`only`/`except_` limit a fixture to some ports; `alt` gives a port its own answer
where the doc says the port differs (a Python int has no width).
"""

from __future__ import annotations

from dataclasses import dataclass, field

MAX_INT = 2147483647
MIN_INT = -2147483648
BIGINT_PORTS = ("py", "rb")
NUMBER_PORTS = ("js", "ts")
# The ports whose reader names the type and so owns the grammar of a numeric token
# (docs/modules/io-input.md): Ruby's when the cast is the class, read(Integer). In
# the other four the grammar is the parser the caller passes, and their drivers pass
# the host's own. Java's driver does too for one token, but readLnInts names its type.
TYPED_READERS = ("c", "cpp", "cs", "go", "rs", "rb")
TYPED_LINE_READERS = (*TYPED_READERS, "java")

NOT_AN_INTEGER = {
    "hex": b"0x10", "binary": b"0b11", "octal": b"0o17", "underscore": b"1_000",
    "exponent": b"1e3", "point": b"5.0", "trailing_letters": b"12abc", "trailing_sign": b"5-",
    "sign_alone": b"+", "two_signs": b"--5", "arabic_indic_digit": "\u0663".encode(),
    "fullwidth_digits": "\uff11\uff12".encode(),
}
NOT_A_FLOAT = {
    "hex": b"0x10", "hex_float": b"0x1p3", "binary_exponent": b"1p3", "nan_payload": b"nan(abc)",
    "comma": b"1,5", "float_suffix": b"1.5f", "double_suffix": b"1d", "empty_exponent": b"1e",
    "point_alone": b".", "underscore": b"1_0", "two_points": b"1.5.2", "half_a_word": b"infinit",
    "past_the_largest": b"1e400", "past_the_lowest": b"-1e400",
    "arabic_indic_digit": "\u0663.5".encode(),
}


@dataclass
class Fixture:
    name: str
    stdin: bytes
    program: list[str]
    expected: list[str]
    only: tuple[str, ...] | None = None
    except_: tuple[str, ...] = ()
    alt: dict[str, list[str]] = field(default_factory=dict)
    closed_stdin: bool = False
    # The module doc has no answer to compare with: only that the process ends
    # cleanly, with no signal and no hang. What each port does is in docs/open-questions.md.
    lenient: bool = False
    # Written to the pipe one byte at a time, each a read of its own.
    dribble: bool = False


FIXTURES = [
    Fixture("plain", b"3\n1 2 3\n", ["int", "ints:3"], ["3", "[1,2,3]"]),
    Fixture("no_final_newline_tokens", b"1 2 3", ["int", "int", "int"], ["1", "2", "3"]),
    Fixture("no_final_newline_line", b"1 2 3", ["ln_ints"], ["[1,2,3]"]),
    Fixture("crlf_tokens", b"1\r\n2 3\r\n", ["int", "int", "int"], ["1", "2", "3"]),
    Fixture("crlf_lines", b"1 2\r\n3 4\r\n", ["ln_ints", "ln_ints"], ["[1,2]", "[3,4]"]),
    Fixture("crlf_line_of_strings", b"a b\r\nc\r\n", ["ln_strs", "ln_strs"], ['["a","b"]', '["c"]']),
    # One byte per write: a value, or a UTF-8 character, split across the reader's refills.
    Fixture("one_byte_at_a_time", b"12 ab\n34", ["int", "str", "int"], ["12", '"ab"', "34"], dribble=True),
    Fixture("one_byte_at_a_time_utf8", "caf\u00e9 1\n".encode(), ["str", "int"], ['"caf\u00e9"', "1"], dribble=True),
    Fixture("leading_blank_lines_token", b"\n\n 5\n", ["int"], ["5"]),
    Fixture("leading_blank_lines_line", b"\n\n1 2\n", ["ln_ints"], ["[1,2]"]),
    Fixture("tabs_and_spaces", b"1\t2   3\n", ["int", "int", "int"], ["1", "2", "3"]),
    Fixture("trailing_spaces_on_a_line", b"1 2   \n3\n", ["ln_ints", "ln_ints"], ["[1,2]", "[3]"]),
    Fixture("eof_at_start", b"", ["int"], ["!"]),
    Fixture("eof_at_start_line", b"", ["ln_ints"], ["!"]),
    Fixture("eof_reading_a_string", b"", ["str"], ["!"]),
    Fixture("eof_after_tokens", b"1\n", ["int", "int"], ["1", "!"]),
    Fixture("eof_mid_read", b"1 2\n", ["ints:3"], ["!"]),
    Fixture("only_whitespace", b"  \n\t\n", ["int"], ["!"]),
    Fixture("unparseable_token", b"abc\n", ["int"], ["!"]),
    Fixture("unparseable_in_line", b"1 x 3\n", ["ln_ints"], ["!"]),
    Fixture("float_token_is_not_an_int", b"1.5\n", ["int"], ["!"],
            alt={p: ["1.5"] for p in NUMBER_PORTS}),
    Fixture("floats", b"1.5 -2e3\n", ["float", "float"], ["~1.5", "~-2000"]),
    Fixture("strings", b"h\xc3\xa9llo w\xc3\xb6rld\n", ["str", "str"], ['"héllo"', '"wörld"']),
    Fixture("strings_on_a_line", b"a bc\n", ["ln_strs"], ['["a","bc"]']),
    Fixture("read_then_line", b"1 2\n3 4\n", ["int", "ln_ints", "ln_ints"], ["1", "[2]", "[3,4]"]),
    Fixture("line_then_read", b"1 2\n3 4\n", ["ln_ints", "int", "int"], ["[1,2]", "3", "4"]),
    Fixture("skip_one", b"1 2 3\n", ["skip", "int"], ["2"]),
    Fixture("skip_many", b"1 2 3\n", ["skip_n:2", "int"], ["3"]),
    Fixture("skip_line", b"1 2\n3\n", ["skip_ln", "int"], ["3"]),
    Fixture("skip_line_on_blank", b"\n1 2\n3\n", ["skip_ln", "int"], ["3"]),
    Fixture("skip_then_line", b"9 1 2\n", ["skip", "ln_ints"], ["[1,2]"]),
    Fixture("skip_past_end", b"", ["skip"], ["!"]),
    Fixture("skip_n_past_end", b"1\n", ["skip_n:2"], ["!"]),
    Fixture("skip_line_past_end", b"", ["skip_ln"], ["!"]),
    Fixture("int_max", f"{MAX_INT}\n".encode(), ["int"], [str(MAX_INT)]),
    Fixture("int_min", f"{MIN_INT}\n".encode(), ["int"], [str(MIN_INT)]),
    Fixture("int_overflow", f"{MAX_INT + 1}\n".encode(), ["int"], ["!"],
            alt={p: [str(MAX_INT + 1)] for p in (*BIGINT_PORTS, *NUMBER_PORTS)}),
    Fixture("int_underflow", f"{MIN_INT - 1}\n".encode(), ["int"], ["!"],
            alt={p: [str(MIN_INT - 1)] for p in (*BIGINT_PORTS, *NUMBER_PORTS)}),
    Fixture("long_max", b"9223372036854775807\n", ["long"], ["9223372036854775807"],
            alt={p: ["9223372036854776000"] for p in NUMBER_PORTS}),
    Fixture("long_overflow", b"9223372036854775808\n", ["long"], ["!"],
            alt={"py": ["9223372036854775808"], "rb": ["9223372036854775808"],
                 "js": ["9223372036854776000"], "ts": ["9223372036854776000"]}),
    # Number() treats U+FEFF as whitespace, so JavaScript's caller-supplied parser takes it.
    Fixture("bom_before_a_number", b"\xef\xbb\xbf5\n", ["int"], ["!"], alt={p: ["5"] for p in NUMBER_PORTS}),
    # Not C#: the runtime's own files take the freed descriptor 0, so its reader sees those.
    Fixture("closed_stdin", b"", ["int"], ["!"], closed_stdin=True, except_=("cs",)),
    Fixture("long_token_as_string", b"a" * 1_000_000 + b"\n", ["ln_strs"], ['["' + "a" * 1_000_000 + '"]']),
    Fixture("many_digits_as_int", b"9" * 100_000 + b"\n", ["int"], ["!"],
            except_=NUMBER_PORTS, alt={"rb": ["9" * 100_000]}),  # Python's int() refuses it past 4300 digits
    Fixture("long_line", (" ".join(["7"] * 200_000) + "\n").encode(), ["ln_ints"],
            ["[" + ",".join(["7"] * 200_000) + "]"]),
    Fixture("invalid_utf8_token", b"\xff\xfe 5\n", ["skip", "int"], ["5"], lenient=True),
    Fixture("nul_inside_a_line", b"1\x002 3\n", ["skip", "int"], ["3"], lenient=True),

    # The grammar of a numeric token: decimal, with one optional sign.
    Fixture("integer_tokens", b"+5 -0 010 08 -7\n", ["int"] * 5, ["5", "0", "10", "8", "-7"], only=TYPED_READERS),
    Fixture("integer_tokens_on_a_line", b"+5 -0 010 08 -7\n", ["ln_ints"], ["[5,0,10,8,-7]"], only=TYPED_LINE_READERS),
    *[Fixture(f"not_an_integer_{name}", token + b"\n", ["int"], ["!"], only=TYPED_READERS)
      for name, token in NOT_AN_INTEGER.items()],
    *[Fixture(f"not_an_integer_on_a_line_{name}", b"1 " + token + b" 3\n", ["ln_ints"], ["!"], only=TYPED_LINE_READERS)
      for name, token in NOT_AN_INTEGER.items()],
    Fixture("float_tokens", b"1.5 -2 +3 .5 5. 1e3 1E-2 +1.5e+2 010\n", ["float"] * 9,
            ["~1.5", "~-2", "~3", "~0.5", "~5", "~1000", "~0.01", "~150", "~10"], only=TYPED_READERS),
    Fixture("float_words_in_any_case", b"inf -inf +INF Infinity -iNfInItY nan NaN -nan +NAN\n", ["float"] * 9,
            ["~inf", "~-inf", "~inf", "~inf", "~-inf", "~nan", "~nan", "~nan", "~nan"], only=TYPED_READERS),
    # Past the largest value is out of range, as for an integer; under the smallest rounds.
    Fixture("float_at_the_edges", b"1.7976931348623157e308 5e-324 1e-400 2.2250738585072011e-308\n", ["float"] * 4,
            ["~1.7976931348623157e308", "~5e-324", "~0", "~2.225073858507201e-308"], only=TYPED_READERS),
    *[Fixture(f"not_a_float_{name}", token + b"\n", ["float"], ["!"], only=TYPED_READERS)
      for name, token in NOT_A_FLOAT.items()],
]
