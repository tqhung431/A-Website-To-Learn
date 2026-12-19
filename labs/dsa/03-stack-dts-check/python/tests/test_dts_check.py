import unittest
from pathlib import Path

from dts_check import dts_check
from dts_errors import DTS_MAX_DEPTH, Kind
from fixed_stack import FixedStack

SAMPLES = Path(__file__).resolve().parents[2] / "samples"


def where(e):
    return (e.kind, e.line, e.col, e.found, e.expected)


class TestFixedStack(unittest.TestCase):
    def test_basics(self):
        s = FixedStack(2)
        self.assertIsNone(s.pop())
        self.assertIsNone(s.peek())
        self.assertTrue(s.push(1))
        self.assertTrue(s.push(2))
        self.assertFalse(s.push(3))  # full
        self.assertEqual((s.peek(), len(s)), (2, 2))
        self.assertEqual(s.pop(), 2)
        self.assertEqual(s.pop(), 1)
        self.assertIsNone(s.pop())

    def test_holds_anything(self):
        s = FixedStack(3)
        s.push("a")
        s.push(("{", 1, 2))
        self.assertEqual(s.pop(), ("{", 1, 2))
        self.assertEqual(s.peek(), "a")


class TestDtsCheck(unittest.TestCase):
    def test_balanced_sources(self):
        for src in ("", "/ { };", "/ { a { reg = <0x0 0x1000>; b = [00 11]; }; };", "x = <(1 + (2 * 3))>;"):
            self.assertIsNone(dts_check(src), src)

    def test_ignores_strings_and_comments(self):
        for src in ('/ { s = "}}}>>]"; };', '/ { s = "a \\" } b"; };', "/ { // } ] >\n};", "/ { /* } \n ] */ };"):
            self.assertIsNone(dts_check(src), src)

    def test_unexpected_close(self):
        self.assertEqual(where(dts_check("/ { };\n};")), (Kind.UNEXPECTED_CLOSE, 2, 1, "}", None))

    def test_mismatch_reports_expected_closer(self):
        # the '<' on line 2 is closed by '}' on line 3
        e = dts_check("/ {\n\treg = <0x0 0x1000;\n};\n")
        self.assertEqual(where(e), (Kind.MISMATCH, 3, 1, "}", ">"))

    def test_unclosed_points_at_innermost_opener(self):
        e = dts_check("/ {\n\tnode {\n\t\tx = <1>;\n")
        self.assertEqual(where(e), (Kind.UNCLOSED, 2, 7, "{", "}"))  # "node {", not "/ {"

    def test_depth_limit(self):
        self.assertIsNone(dts_check("{" * DTS_MAX_DEPTH + "}" * DTS_MAX_DEPTH))  # exactly the limit
        e = dts_check("(" * (DTS_MAX_DEPTH + 1))
        self.assertEqual((e.kind, e.col), (Kind.TOO_DEEP, DTS_MAX_DEPTH + 1))

    def test_unterminated(self):
        e = dts_check('/ {\n\ts = "oops;\n};\n')
        self.assertEqual((e.kind, e.line, e.col), (Kind.UNTERMINATED, 2, 6))
        self.assertEqual(dts_check("/ { /* never closed").kind, Kind.UNTERMINATED)

    def test_sample_files(self):
        self.assertIsNone(dts_check((SAMPLES / "good.dts").read_text()))
        self.assertIsNotNone(dts_check((SAMPLES / "bad.dts").read_text()))


if __name__ == "__main__":
    unittest.main()
