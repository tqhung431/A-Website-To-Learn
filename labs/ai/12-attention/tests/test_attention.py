import math
import unittest

import numpy as np

from attention import (attention, block, causal_mask, merge_heads, multi_head_attention,
                       positional_encoding, random_block_params, split_heads)


def attention_loops(Q, K, V, causal):
    """Reference: one token at a time, plain Python sums."""
    T, d = Q.shape
    out = np.zeros((T, V.shape[1]))
    for i in range(T):
        js = range(i + 1) if causal else range(T)
        s = [sum(Q[i, k] * K[j, k] for k in range(d)) / math.sqrt(d) for j in js]
        m = max(s)
        e = [math.exp(x - m) for x in s]
        for w, j in zip(e, js):
            out[i] += w / sum(e) * V[j]
    return out


class TestAttention(unittest.TestCase):
    def setUp(self):
        rng = np.random.default_rng(0)
        self.Q, self.K, self.V = rng.normal(size=(3, 5, 4))

    def test_mask(self):
        np.testing.assert_array_equal(causal_mask(3), [[1, 0, 0], [1, 1, 0], [1, 1, 1]])

    def test_matches_loops(self):
        for causal in (False, True):
            out, w = attention(self.Q, self.K, self.V, causal_mask(5) if causal else None)
            np.testing.assert_allclose(out, attention_loops(self.Q, self.K, self.V, causal), atol=1e-12)
            np.testing.assert_allclose(w.sum(axis=-1), 1)
        _, w = attention(self.Q, self.K, self.V, causal_mask(5))
        self.assertTrue((np.triu(w, 1) == 0).all())

    def test_batched_heads(self):
        Q = np.stack([self.Q, self.K])
        out, _ = attention(Q, Q, Q)
        np.testing.assert_allclose(out[1], attention(self.K, self.K, self.K)[0])

    def test_heads(self):
        X = np.arange(24.0).reshape(3, 8)
        H = split_heads(X, 2)
        self.assertEqual(H.shape, (2, 3, 4))
        np.testing.assert_array_equal(H[1, 0], [4, 5, 6, 7])
        np.testing.assert_array_equal(merge_heads(H), X)


class TestBlock(unittest.TestCase):
    def setUp(self):
        self.rng = np.random.default_rng(1)
        self.p = random_block_params(8, 32, self.rng)
        self.X = self.rng.normal(size=(6, 8))

    def test_mha_heads_are_independent_attentions(self):
        p = self.p
        out, w = multi_head_attention(self.X, p["Wq"], p["Wk"], p["Wv"], p["Wo"], 2)
        self.assertEqual((out.shape, w.shape), ((6, 8), (2, 6, 6)))
        Q, K, V = self.X @ p["Wq"], self.X @ p["Wk"], self.X @ p["Wv"]
        head1 = attention_loops(Q[:, 4:], K[:, 4:], V[:, 4:], True)
        np.testing.assert_allclose(split_heads(out @ np.linalg.inv(p["Wo"]), 2)[1], head1, atol=1e-9)

    def test_causal_block_ignores_the_future(self):
        out = block(self.X, self.p, 2)
        Y = self.X.copy()
        Y[4:] = self.rng.normal(size=(2, 8))  # change the last two tokens
        out2 = block(Y, self.p, 2)
        np.testing.assert_allclose(out2[:4], out[:4], atol=1e-12)
        self.assertFalse(np.allclose(out2[4:], out[4:]))

    def test_positional_encoding(self):
        PE = positional_encoding(50, 16)
        self.assertEqual(PE.shape, (50, 16))
        np.testing.assert_allclose(PE[0], [0, 1] * 8)
        self.assertAlmostEqual(PE[3, 2], math.sin(3 / 10000 ** (2 / 16)))
        self.assertAlmostEqual(PE[3, 3], math.cos(3 / 10000 ** (2 / 16)))
        D = ((PE[:, None] - PE[None]) ** 2).sum(-1)
        self.assertTrue((D + np.eye(50) > 1e-6).all())  # every position is different

    def test_layer_norm_inside_block(self):
        from attention import layer_norm

        Z = layer_norm(self.X * 100 + 7, np.ones(8), np.zeros(8))
        np.testing.assert_allclose(Z.mean(axis=1), 0, atol=1e-9)
        np.testing.assert_allclose(Z.var(axis=1), 1, atol=1e-4)
        x = np.array([[1.0, 1.01, 0.99, 1.0]])  # variance 5e-5: here eps placement matters
        want = (x - x.mean()) / np.sqrt(x.var() + 1e-5) * 2 + 1
        np.testing.assert_allclose(layer_norm(x, np.full(4, 2.0), np.ones(4)), want, rtol=1e-9)
