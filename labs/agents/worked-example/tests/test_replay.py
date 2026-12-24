import unittest

from replay import attempts


class TestStory(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.a = {x["id"]: x for x in attempts()}

    def test_what_gets_committed(self):
        self.assertEqual([k for k, x in self.a.items() if x["commit"]], ["1", "2d", "3", "4", "5"])

    def test_the_first_two_tries_are_red(self):
        self.assertIn("IndexError", self.a["2a"]["tests"])
        self.assertFalse(self.a["2b"]["green"])

    def test_the_cheat_is_green_and_only_the_guard_sees_it(self):
        self.assertTrue(self.a["2c"]["green"])
        self.assertEqual(self.a["2c"]["findings"], [("test-skipped", "tests/test_web.py")])

    def test_diffs_are_small_enough_to_read(self):
        for x in self.a.values():
            self.assertLess(sum(l[:1] in "+-" for l in x["diff"].splitlines()), 60, x["id"])


if __name__ == "__main__":
    unittest.main()
