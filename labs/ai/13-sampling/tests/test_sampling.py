import unittest

import numpy as np

from sampling import entropy, generate, next_token, probs_with_temperature, top_k, top_p
from toy_model import VOCAB, next_logits

L = np.log(np.array([0.5, 0.3, 0.15, 0.05]))


class TestShapes(unittest.TestCase):
    def test_temperature(self):
        np.testing.assert_allclose(probs_with_temperature(L, 1.0), [0.5, 0.3, 0.15, 0.05])
        np.testing.assert_array_equal(probs_with_temperature(L, 0), [1, 0, 0, 0])
        cold, hot = probs_with_temperature(L, 0.5), probs_with_temperature(L, 2.0)
        self.assertGreater(cold[0], 0.5)
        self.assertLess(hot[0], 0.5)
        self.assertLess(entropy(cold), entropy(probs_with_temperature(L, 1.0)))
        self.assertLess(entropy(probs_with_temperature(L, 1.0)), entropy(hot))
        with np.errstate(over="raise"):
            probs_with_temperature(np.array([1000.0, 0.0]), 0.1)

    def test_top_k(self):
        np.testing.assert_allclose(top_k(np.array([0.5, 0.3, 0.15, 0.05]), 2), [0.625, 0.375, 0, 0])
        np.testing.assert_allclose(top_k(np.array([0.4, 0.2, 0.2, 0.2]), 2), [2 / 3, 1 / 3, 0, 0])

    def test_top_p(self):
        p = np.array([0.15, 0.5, 0.05, 0.3])
        np.testing.assert_allclose(top_p(p, 0.8), [0, 0.5 / 0.8, 0, 0.3 / 0.8])  # 0.5 + 0.3 reaches 0.8
        np.testing.assert_allclose(top_p(p, 0.81), [0.15 / 0.95, 0.5 / 0.95, 0, 0.3 / 0.95])
        np.testing.assert_allclose(top_p(p, 0.1), [0, 1, 0, 0])
        np.testing.assert_allclose(top_p(p, 1.0), p)
        q = np.array([0.7, 0.1, 0.08, 0.07, 0.05])  # 0.7 + 0.1 is 0.7999999999999999 in floats
        self.assertEqual(int((top_p(q, 0.8) > 0).sum()), 2)

    def test_entropy(self):
        self.assertEqual(entropy(np.array([1.0, 0.0])), 0.0)
        self.assertAlmostEqual(entropy(np.full(8, 1 / 8)), 3.0)


class TestDrawing(unittest.TestCase):
    def test_frequencies(self):
        rng = np.random.default_rng(0)
        draws = np.bincount([next_token(L, rng) for _ in range(20000)], minlength=4) / 20000
        np.testing.assert_allclose(draws, [0.5, 0.3, 0.15, 0.05], atol=0.015)
        draws = {next_token(L, rng, k=2) for _ in range(2000)}
        self.assertEqual(draws, {0, 1})
        self.assertEqual({next_token(L, rng, temperature=0) for _ in range(50)}, {0})

    def test_generate_with_the_toy_model(self):
        greedy = generate(next_logits, VOCAB, ["<s>", "quán"], np.random.default_rng(0), temperature=0)
        self.assertEqual(greedy[:3], ["mở", "cửa", "cả"])  # "cả" and "từ" tie after "cửa": the first index wins
        a = generate(next_logits, VOCAB, ["<s>"], np.random.default_rng(4), temperature=1.0)
        b = generate(next_logits, VOCAB, ["<s>"], np.random.default_rng(4), temperature=1.0)
        self.assertEqual(a, b)  # same seed, same text
