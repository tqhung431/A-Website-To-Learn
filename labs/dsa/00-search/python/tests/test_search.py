import random
import unittest

from search import binary_search, linear_search

SORTED = [-7, -2, 0, 3, 3, 8, 15, 42]


class TestSearch(unittest.TestCase):
    def test_linear_finds_every_element(self):
        for x in SORTED:
            self.assertEqual(SORTED[linear_search(SORTED, x)], x)
        self.assertIsNone(linear_search(SORTED, 5))

    def test_binary_finds_every_element(self):
        for x in SORTED:
            i = binary_search(SORTED, x)
            self.assertIsNotNone(i, x)
            self.assertEqual(SORTED[i], x)

    def test_binary_missing_keys(self):
        # below the first, between elements, above the last
        for key in (-100, 1, 100):
            self.assertIsNone(binary_search(SORTED, key), key)

    def test_binary_edge_sizes(self):
        self.assertIsNone(binary_search([], 9))  # an empty list must not be read
        self.assertEqual(binary_search([9], 9), 0)
        self.assertIsNone(binary_search([9], 8))

    def test_binary_matches_linear_on_random_data(self):
        rng = random.Random(1)
        a = [rng.randrange(10)]
        for _ in range(999):
            a.append(a[-1] + 1 + rng.randrange(5))  # strictly increasing
        for key in range(-5, a[-1] + 5):
            self.assertEqual(binary_search(a, key), linear_search(a, key), key)

    def test_binary_is_logarithmic(self):
        # Count reads: a list subclass sees every a[i]. Walking the list, `in` and index()
        # would read it without a[i], so they are refused outright: they are linear scans.
        class Counting(list):
            reads = 0

            def __getitem__(self, i):
                Counting.reads += 1
                return list.__getitem__(self, i)

            def _linear(self, *args):
                raise AssertionError("binary_search walked the whole list: that is a linear scan")

            __iter__ = __contains__ = index = count = _linear

        a = Counting(range(0, 2_000_000, 2))
        for key in (0, 1, 999_998, 1_999_998, -1):
            Counting.reads = 0
            binary_search(a, key)
            self.assertLessEqual(Counting.reads, 2 * 21, key)  # 2 reads per step, log2(1e6) = 20

