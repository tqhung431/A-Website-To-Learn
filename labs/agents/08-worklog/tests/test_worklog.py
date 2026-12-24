import unittest

from log import records
from worklog import advice, perception_gap, saved_minutes, summarize


def rec(cat="a", human=10, est=30, merged=True, felt=True, dollars=1.0):
    return {"category": cat, "human": human, "estimate": est, "merged": merged, "felt_faster": felt, "dollars": dollars}


class TestWorklog(unittest.TestCase):
    def test_saved(self):
        self.assertEqual(saved_minutes(rec(human=10, est=30)), 20)
        self.assertEqual(saved_minutes(rec(human=40, est=30)), -10)
        self.assertEqual(saved_minutes(rec(human=25, est=30, merged=False)), -25)

    def test_summarize(self):
        s = summarize([rec("b", dollars=0.5), rec("a", merged=False, dollars=2.0), rec("b", human=50, dollars=1.5)])
        self.assertEqual(list(s), ["b", "a"])
        self.assertEqual(s["b"], {"n": 2, "merged": 2, "merge_rate": 1.0, "dollars": 2.0,
                                  "dollars_per_merged": 1.0, "human": 60, "saved": 0})
        self.assertIsNone(s["a"]["dollars_per_merged"])
        self.assertEqual((s["a"]["saved"], s["a"]["merge_rate"]), (-10, 0.0))

    def test_log(self):
        s = summarize(records())
        self.assertEqual({k: v["saved"] for k, v in s.items()},
                         {"tests": 68, "boilerplate": 51, "legacy-bug": -105, "own-refactor": 175, "ui-tweak": -25})
        self.assertAlmostEqual(s["legacy-bug"]["dollars_per_merged"], 14.8 / 4)
        by_setup = summarize(records(), key="setup")
        self.assertEqual(by_setup["haiku-5-5 low"]["merged"], 3)

    def test_perception(self):
        felt, real = perception_gap(records())
        self.assertAlmostEqual(felt, 18 / 22)
        self.assertAlmostEqual(real, 14 / 22)

    def test_advice(self):
        self.assertEqual(advice(summarize(records())), [
            ("legacy-bug", "slower than by hand: do it yourself, or split it into tasks with a check"),
            ("ui-tweak", "slower than by hand: do it yourself, or split it into tasks with a check")])
        s = {"x": {"saved": 5, "merge_rate": 0.5}, "y": {"saved": 5, "merge_rate": 0.9}}
        self.assertEqual(advice(s), [("x", "too many abandoned: write a better brief or use a stronger setup")])
        both = {"z": {"saved": -5, "merge_rate": 0.5}}
        self.assertEqual(advice(both), [("z", "slower than by hand: do it yourself, or split it into tasks with a check")])


if __name__ == "__main__":
    unittest.main()
