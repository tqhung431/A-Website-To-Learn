import unittest

import numpy as np

from bigram import build_vocab, count_bigrams, nll, sample, to_probs
from names import split


class TestCounts(unittest.TestCase):
    def test_counts_by_hand(self):
        itos, stoi = build_vocab(["ab", "b"])
        self.assertEqual(itos, [".", "a", "b"])
        N = count_bigrams(["ab", "b"], stoi)
        # .a ab b. .b b.
        np.testing.assert_array_equal(N, [[0, 1, 1], [0, 0, 1], [2, 0, 0]])

    def test_probs(self):
        N = np.array([[0, 2], [1, 1]])
        np.testing.assert_allclose(to_probs(N, 0.0), [[0, 1], [0.5, 0.5]])
        np.testing.assert_allclose(to_probs(N, 1.0), [[0.25, 0.75], [0.5, 0.5]])

    def test_nll(self):
        _, stoi = build_vocab(["ab"])
        P = np.full((3, 3), 1 / 3)
        self.assertAlmostEqual(nll(["ab", "ba"], P, stoi), np.log(3))
        N = count_bigrams(["ab"], stoi)
        self.assertAlmostEqual(nll(["ab"], to_probs(N, 0.0), stoi), 0.0)


class TestModel(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.train, cls.test = split()
        cls.itos, cls.stoi = build_vocab(cls.train + cls.test)
        cls.N = count_bigrams(cls.train, cls.stoi)

    def test_learns_something(self):
        V = len(self.itos)
        P = to_probs(self.N, 0.5)
        self.assertLess(nll(self.test, P, self.stoi), np.log(V) - 1.0)

    def test_smoothing_keeps_unseen_pairs_finite(self):
        i, j = np.argwhere(self.N[1:, 1:] == 0)[0] + 1  # two characters never seen next to each other
        new = self.test + [self.itos[i] + self.itos[j]]
        with np.errstate(divide="ignore"):
            self.assertEqual(nll(new, to_probs(self.N, 0.0), self.stoi), np.inf)
        self.assertTrue(np.isfinite(nll(new, to_probs(self.N, 0.1), self.stoi)))

    def test_sampling(self):
        P = to_probs(self.N, 0.1)
        a = [sample(P, self.itos, np.random.default_rng(5)) for _ in range(3)]
        b = [sample(P, self.itos, np.random.default_rng(5)) for _ in range(3)]
        self.assertEqual(a, b)
        toy = np.array([[0.0, 0.6, 0.4], [0.7, 0.2, 0.1], [0.5, 0.3, 0.2]])
        cold = {sample(toy, [".", "a", "b"], np.random.default_rng(s), temperature=0.05) for s in range(20)}
        self.assertEqual(cold, {"a"})  # cold: always the most likely character
        warm = {sample(toy, [".", "a", "b"], np.random.default_rng(s), temperature=1.0) for s in range(20)}
        self.assertGreater(len(warm), 3)
        hot = {sample(P, self.itos, np.random.default_rng(s), temperature=1.0) for s in range(10)}
        self.assertGreater(len(hot), 5)
