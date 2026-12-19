import random
import unittest
from itertools import combinations
from pathlib import Path

from features import BitTable, Feature, KnapsackResult, parse_features
from knapsack import knapsack

SAMPLES = Path(__file__).resolve().parents[2] / "samples"


def feat(kib, value):
    return Feature("f", kib, value)


def consistent(f, budget, r):
    """Is r.chosen a subset that fits and is worth exactly r.value?"""
    picked = [x for x, c in zip(f, r.chosen) if c]
    return len(r.chosen) == len(f) and sum(x.kib for x in picked) <= budget and sum(x.value for x in picked) == r.value


def brute(f, budget):
    return max(sum(x.value for x in s) for k in range(len(f) + 1)
               for s in combinations(f, k) if sum(x.kib for x in s) <= budget)


class TestKnapsack(unittest.TestCase):
    def test_bit_table(self):
        t = BitTable(3, 130)
        t.set(1, 0)
        t.set(2, 129)
        self.assertTrue(t.get(1, 0) and t.get(2, 129) and not t.get(0, 0) and not t.get(1, 129))
        self.assertEqual(t.nbytes(), 3 * 17)

    def test_textbook_example(self):
        f = [feat(10, 60), feat(20, 100), feat(30, 120)]
        r = knapsack(f, 50)
        self.assertEqual(r, KnapsackResult(220, [False, True, True]))  # not the best-ratio item
        self.assertTrue(consistent(f, 50, r))

    def test_each_feature_at_most_once(self):
        self.assertEqual(knapsack([feat(10, 10)], 100), KnapsackResult(10, [True]))  # not 10 times

    def test_edge_cases(self):
        self.assertEqual(knapsack([feat(200, 99)], 100), KnapsackResult(0, [False]))  # does not fit
        self.assertEqual(knapsack([], 100).value, 0)
        f = [feat(0, 7), feat(5, 3)]  # the first costs nothing: always worth taking
        self.assertEqual(knapsack(f, 0), KnapsackResult(7, [True, False]))
        self.assertEqual(knapsack(f, 5), KnapsackResult(10, [True, True]))

    def test_matches_brute_force(self):
        rng = random.Random(41)
        for rnd in range(150):
            f = [feat(rng.randrange(120), rng.randrange(100)) for _ in range(1 + rng.randrange(11))]
            budget = rng.randrange(300)
            r = knapsack(f, budget)
            self.assertEqual(r.value, brute(f, budget), f"round {rnd}")
            self.assertTrue(consistent(f, budget, r), f"round {rnd}")

    def test_sample_features(self):
        f = parse_features((SAMPLES / "features.txt").read_text())
        self.assertEqual(len(f), 13)
        r = knapsack(f, 1024)
        self.assertEqual(r.value, 565)
        self.assertTrue(consistent(f, 1024, r))


if __name__ == "__main__":
    unittest.main()
