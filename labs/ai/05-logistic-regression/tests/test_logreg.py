import unittest

import numpy as np

from data import split
from logreg import bce, bce_grad, fit, predict, predict_proba, sigmoid
from scaling import Scaler


class TestPieces(unittest.TestCase):
    def test_sigmoid(self):
        np.testing.assert_allclose(sigmoid(np.array([0.0, 2.0, -2.0])), [0.5, 1 / (1 + np.exp(-2)), 1 / (1 + np.exp(2))])
        with np.errstate(over="raise"):
            s = sigmoid(np.array([-1000.0, 1000.0]))
        np.testing.assert_allclose(s, [0.0, 1.0])

    def test_bce(self):
        self.assertAlmostEqual(bce(np.array([0.5, 0.5]), np.array([1.0, 0.0])), np.log(2))
        self.assertLess(bce(np.array([0.9]), np.array([1.0])), bce(np.array([0.6]), np.array([1.0])))
        self.assertTrue(np.isfinite(bce(np.array([0.0, 1.0]), np.array([1.0, 0.0]))))

    def test_grad_matches_numerical(self):
        rng = np.random.default_rng(0)
        Xb = np.column_stack([np.ones(30), rng.normal(size=(30, 2))])
        y = (rng.random(30) < 0.4).astype(float)
        w = rng.normal(size=3)
        for l2 in (0.0, 0.3):
            f = lambda v: bce(sigmoid(Xb @ v), y) + l2 / 2 * (v[1:] ** 2).sum()
            num = np.array([(f(w + e) - f(w - e)) / 2e-6 for e in np.eye(3) * 1e-6])
            np.testing.assert_allclose(bce_grad(Xb, y, w, l2), num, rtol=1e-5, atol=1e-8)


class TestNoShow(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        (cls.X, cls.y), (cls.Xt, cls.yt) = split()
        cls.scale = Scaler(cls.X)
        cls.w, cls.losses = fit(cls.scale(cls.X), cls.y)

    def test_loss_goes_down_and_beats_the_base_rate(self):
        self.assertLess(self.losses[-1], self.losses[0])
        base = np.full(len(self.yt), self.y.mean())
        self.assertLess(bce(predict_proba(self.scale(self.Xt), self.w), self.yt), bce(base, self.yt) - 0.015)

    def test_signs_of_the_weights(self):
        lead, first, paid, dist = self.w[1:]
        self.assertGreater(lead, 0)  # ordering far ahead: more likely to forget
        self.assertGreater(first, 0)
        self.assertLess(paid, 0)  # paid in the app: comes to pick up
        self.assertGreater(dist, 0)

    def test_threshold(self):
        Xb = self.scale(self.Xt)
        self.assertGreater(predict(Xb, self.w, 0.2).sum(), predict(Xb, self.w, 0.5).sum())
        np.testing.assert_array_equal(np.unique(predict(Xb, self.w)), [0.0, 1.0])
