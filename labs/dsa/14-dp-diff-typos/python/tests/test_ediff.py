import functools
import random
import unittest
from pathlib import Path

from ediff import edit_distance, line_diff
from edits import Edit, Op, suggest

SAMPLES = Path(__file__).resolve().parents[2] / "samples"


def ed_ref(a, b):
    """Reference: the full (n+1) x (m+1) table."""
    d = [[i + j if i == 0 or j == 0 else 0 for j in range(len(b) + 1)] for i in range(len(a) + 1)]
    for i in range(1, len(a) + 1):
        for j in range(1, len(b) + 1):
            d[i][j] = min(d[i - 1][j - 1] + (a[i - 1] != b[j - 1]), d[i - 1][j] + 1, d[i][j - 1] + 1)
    return d[len(a)][len(b)]


def lcs_ref(a, b):
    @functools.cache
    def go(i, j):
        if i == len(a) or j == len(b):
            return 0
        return 1 + go(i + 1, j + 1) if a[i] == b[j] else max(go(i + 1, j), go(i, j + 1))
    return go(0, 0)


class TestEditDistance(unittest.TestCase):
    def test_known_pairs(self):
        for a, b, d in (("kitten", "sitting", 3), ("flaw", "lawn", 2), ("", "abc", 3), ("abc", "", 3),
                        ("", "", 0), ("CONFIG_VFAT_FS", "CONFIG_VFAT_FS", 0),
                        ("CONFIG_VFAT_FSS", "CONFIG_VFAT_FS", 1),
                        ("CONFIG_SPI_BCM2385", "CONFIG_SPI_BCM2835", 2)):  # a swap is two edits
            self.assertEqual(edit_distance(a, b), d, (a, b))

    def test_matches_full_table(self):
        rng = random.Random(43)
        for _ in range(1000):
            a, b = ("".join(rng.choice("abcd") for _ in range(rng.randrange(25))) for _ in range(2))
            d = edit_distance(a, b)
            self.assertEqual(d, ed_ref(a, b), (a, b))
            self.assertEqual(d, edit_distance(b, a))  # symmetric

    def test_suggest_kconfig_names(self):
        names = ["CONFIG_VFAT_FS", "CONFIG_USB_SERIAL", "CONFIG_SPI_BCM2835", "CONFIG_MSDOS_FS"]
        s = functools.partial(suggest, dict_words=names, maxdist=2, edit_distance=edit_distance)
        self.assertEqual(s("CONFIG_VFAT_FSS"), 0)
        self.assertEqual(s("CONFIG_USB_SERAL"), 1)
        self.assertEqual(s("CONFIG_SPI_BCM2385"), 2)
        self.assertIsNone(s("CONFIG_MY_VENDOR_HACK"))

    def test_sample_typos(self):
        known = [l for l in (SAMPLES / "known.txt").read_text().splitlines() if l.startswith("CONFIG_")]
        self.assertEqual(len(known), 1586)
        i = suggest("CONFIG_VFAT_FSS", known, 2, edit_distance)
        self.assertEqual(known[i], "CONFIG_VFAT_FS")


class TestLineDiff(unittest.TestCase):
    def test_small_example(self):
        self.assertEqual(line_diff(["A", "B", "C"], ["A", "C", "D"]),
                         [Edit(Op.SAME, 0, 0), Edit(Op.DELETE, 1, 1), Edit(Op.SAME, 2, 1), Edit(Op.INSERT, 3, 2)])

    def test_deletes_before_inserts(self):
        a, b = ["x", "old", "y"], ["x", "new", "y"]
        self.assertEqual([e.op for e in line_diff(a, b)], [Op.SAME, Op.DELETE, Op.INSERT, Op.SAME])
        self.assertEqual([e.op for e in line_diff([], b)], [Op.INSERT] * 3)  # empty old file
        self.assertEqual([e.op for e in line_diff(a, [])], [Op.DELETE] * 3)

    def test_valid_and_minimal(self):
        # The edits must rebuild both files, and keep exactly an LCS worth of lines.
        rng = random.Random(47)
        for rnd in range(1000):
            a = [rng.choice("abc") for _ in range(rng.randrange(10))]
            b = [rng.choice("abc") for _ in range(rng.randrange(10))]
            ia = ib = same = 0
            for e in line_diff(a, b):
                if e.op is not Op.INSERT:
                    self.assertEqual(e.ai, ia, rnd)
                    ia += 1
                if e.op is not Op.DELETE:
                    self.assertEqual(e.bi, ib, rnd)
                    ib += 1
                if e.op is Op.SAME:
                    self.assertEqual(a[e.ai], b[e.bi])
                    same += 1
            self.assertEqual((ia, ib, same), (len(a), len(b), lcs_ref(a, b)), rnd)


if __name__ == "__main__":
    unittest.main()
