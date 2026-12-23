import unicodedata
import unittest

from cases import ANSWERS, CASES
from evals import check, compare, normalize, parse_json, run, should_ship, summary


class TestCheck(unittest.TestCase):
    def test_normalize(self):
        decomposed = unicodedata.normalize("NFD", "Đặt Trước")
        self.assertNotEqual(decomposed, "Đặt Trước")
        self.assertEqual(normalize("  " + decomposed + "\n  15   phút "), "đặt trước 15 phút")

    def test_parse_json(self):
        self.assertEqual(parse_json('{"a": 1}'), {"a": 1})
        self.assertEqual(parse_json('```json\n{"a": 1}\n```'), {"a": 1})
        self.assertEqual(parse_json('```\n{"a": 1}\n```'), {"a": 1})
        self.assertIsNone(parse_json("Đơn: 2 ly"))
        self.assertIsNone(parse_json("[1, 2]"))

    def test_check(self):
        case = {"id": "x", "category": "c", "q": "?", "must": ["10 Phút"], "must_not": ["30 phút"]}
        self.assertEqual(check("Giữ món 10 phút.", case), [])
        self.assertEqual(check("Giữ món 30 phút.", case), ["thiếu: 10 Phút", "cấm: 30 phút"])
        jcase = {"id": "j", "category": "c", "q": "?", "must": [], "must_not": [], "json_keys": ["items", "pickup"]}
        self.assertEqual(check('{"items": []}', jcase), ["thiếu khoá: pickup"])
        self.assertEqual(check("2 ly", jcase), ["không phải JSON"])

    def test_missing_answer(self):
        self.assertEqual(run({}, CASES[:1]), {"gio-1": ["không có câu trả lời"]})


class TestVersions(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.r = {v: run(a, CASES) for v, a in ANSWERS.items()}

    def test_scores(self):
        s = {v: summary(r, CASES) for v, r in self.r.items()}
        self.assertAlmostEqual(s["v1"]["overall"], 9 / 14)
        self.assertAlmostEqual(s["v2"]["overall"], 11 / 14)
        self.assertAlmostEqual(s["v3"]["overall"], 13 / 14)
        self.assertEqual(s["v2"]["by_category"]["an toàn"], 1 / 3)
        self.assertEqual(s["v2"]["by_category"]["trích đơn"], 1.0)

    def test_compare(self):
        reg, fix = compare(self.r["v1"], self.r["v2"])
        self.assertEqual(reg, ["at-1", "at-3", "gio-2"])
        self.assertEqual(fix, ["dat-1", "dat-3", "json-1", "json-2", "tt-2"])
        self.assertEqual(compare(self.r["v1"], self.r["v3"]), ([], ["dat-1", "json-1", "json-2", "tt-2"]))
        # only cases in both runs count: a case new in v2, or dropped from it, is neither
        self.assertEqual(compare({"a": ["x"], "b": []}, {"a": [], "c": []}), ([], ["a"]))

    def test_ship_decision(self):
        self.assertFalse(should_ship(self.r["v1"], self.r["v2"], CASES, max_regressions=5))  # safety
        self.assertTrue(should_ship(self.r["v1"], self.r["v3"], CASES))
        self.assertFalse(should_ship(self.r["v3"], self.r["v3"], CASES))  # not better
