import unittest

import numpy as np

from data import small
from selection import choose, fit_ridge, mse, poly_features, predict, train_val_split, validation_curve


class TestPieces(unittest.TestCase):
    def test_poly_features(self):
        np.testing.assert_array_equal(poly_features(np.array([2.0, -1.0]), 3), [[2, 4, 8], [-1, 1, -1]])

    def test_split(self):
        tr, va = train_val_split(10, 0.3, np.random.default_rng(0))
        self.assertEqual((len(tr), len(va)), (7, 3))
        self.assertEqual(sorted(np.concatenate([tr, va]).tolist()), list(range(10)))

    def test_ridge_zero_is_least_squares(self):
        rng = np.random.default_rng(1)
        X = rng.normal(size=(40, 3))
        y = 2 + X @ np.array([1.0, -3.0, 0.5]) + rng.normal(0, 0.1, 40)
        want = np.linalg.lstsq(np.column_stack([np.ones(40), X]), y, rcond=None)[0]
        np.testing.assert_allclose(fit_ridge(X, y, 0.0), want, atol=1e-10)

    def test_ridge_shrinks_weights_but_not_the_bias(self):
        x = np.linspace(-1, 1, 20)
        y = 5 + 3 * x
        w = fit_ridge(x[:, None], y, 1e6)
        self.assertLess(abs(w[1]), 1e-3)
        self.assertAlmostEqual(w[0], 5, places=3)  # the mean of y, not pulled to 0


class TestCurve(unittest.TestCase):
    def setUp(self):
        self.x, self.y = small()
        self.tr, self.va = train_val_split(len(self.x), 0.3, np.random.default_rng(0))

    def test_shape_of_the_curve(self):
        rows = validation_curve(self.x, self.y, range(1, 13), 0.0, self.tr, self.va)
        self.assertEqual([r[0] for r in rows], list(range(1, 13)))
        train = [r[1] for r in rows]
        self.assertTrue(all(a >= b - 1e-12 for a, b in zip(train, train[1:])))  # never worse on train
        self.assertEqual(choose(rows), 3)
        self.assertGreater(rows[11][2], 3 * rows[2][2])  # degree 12 is much worse on validation

    def test_choose_takes_the_first_minimum(self):
        self.assertEqual(choose([(1, 0.5, 0.2), (2, 0.4, 0.1), (3, 0.3, 0.1)]), 2)

    def test_ridge_rescues_degree_12(self):
        F = poly_features(self.x, 12)
        plain = fit_ridge(F[self.tr], self.y[self.tr], 0.0)
        ridge = fit_ridge(F[self.tr], self.y[self.tr], 1e-2)
        va = self.va
        self.assertLess(mse(predict(F[va], ridge), self.y[va]), mse(predict(F[va], plain), self.y[va]) / 2)
        self.assertLess(np.abs(ridge[1:]).max(), np.abs(plain[1:]).max() / 100)
