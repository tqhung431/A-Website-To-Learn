import unittest

import numpy as np

from data import spiral
from mlp import accuracy, backward, forward, init_params, softmax_cross_entropy, train


class TestPieces(unittest.TestCase):
    def test_init(self):
        p = init_params([2, 64, 3], np.random.default_rng(0))
        self.assertEqual([(W.shape, b.shape) for W, b in p], [((2, 64), (64,)), ((64, 3), (3,))])
        self.assertTrue((p[0][1] == 0).all())
        big = init_params([400, 300], np.random.default_rng(0))[0][0]
        self.assertAlmostEqual(big.std(), np.sqrt(2 / 400), delta=0.003)

    def test_forward_shapes_and_relu(self):
        p = [(np.array([[1.0, -1.0]]), np.zeros(2)), (np.array([[1.0], [1.0]]), np.array([0.5]))]
        out, cache = forward(p, np.array([[2.0], [-3.0]]))
        np.testing.assert_allclose(out, [[2.5], [3.5]])  # relu(2, -2) = (2, 0); relu(-3, 3) = (0, 3)
        self.assertEqual(len(cache), 2)

    def test_softmax_ce(self):
        loss, d = softmax_cross_entropy(np.array([[0.0, 0.0], [1000.0, 0.0]]), np.array([0, 0]))
        self.assertAlmostEqual(loss, np.log(2) / 2)
        np.testing.assert_allclose(d, [[-0.25, 0.25], [0.0, 0.0]], atol=1e-12)

    def test_gradient_check(self):
        rng = np.random.default_rng(3)
        X = rng.normal(size=(8, 3))
        y = rng.integers(0, 4, 8)
        params = init_params([3, 5, 6, 4], rng)
        logits, cache = forward(params, X)
        grads = backward(params, cache, softmax_cross_entropy(logits, y)[1])
        eps = 1e-6
        for li, (W, b) in enumerate(params):
            for arr, g in ((W, grads[li][0]), (b, grads[li][1])):
                for idx in [(0,) * arr.ndim, tuple(s - 1 for s in arr.shape)]:
                    old = arr[idx]
                    arr[idx] = old + eps
                    up = softmax_cross_entropy(forward(params, X)[0], y)[0]
                    arr[idx] = old - eps
                    dn = softmax_cross_entropy(forward(params, X)[0], y)[0]
                    arr[idx] = old
                    self.assertAlmostEqual(g[idx], (up - dn) / (2 * eps), places=6)


class TestSpiral(unittest.TestCase):
    def test_linear_fails_hidden_layer_works(self):
        X, y = spiral()
        lin, _ = train(X, y, [2, 3], lr=1.0, epochs=300)
        deep, losses = train(X, y, [2, 64, 3], lr=1.0, epochs=1000)
        self.assertLess(accuracy(lin, X, y), 0.6)
        self.assertGreater(accuracy(deep, X, y), 0.95)
        self.assertLess(losses[-1], losses[0] / 5)
        Xt, yt = spiral(seed=1)
        self.assertGreater(accuracy(deep, Xt, yt), 0.9)

    def test_minibatches(self):
        X, y = spiral()
        p, losses = train(X, y, [2, 64, 3], lr=0.5, epochs=150, batch_size=32, seed=2)
        self.assertGreater(accuracy(p, X, y), 0.9)
