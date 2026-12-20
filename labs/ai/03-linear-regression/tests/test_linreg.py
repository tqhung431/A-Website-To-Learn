import unittest

import numpy as np

from data import TRUE_W, year
from linreg import add_bias, fit_closed_form, fit_gd, mse, mse_grad, predict, r2


def standardize(X):
    return (X - X.mean(axis=0)) / X.std(axis=0)


class TestPieces(unittest.TestCase):
    def test_bias_predict_mse(self):
        Xb = add_bias(np.array([[2.0], [3.0]]))
        np.testing.assert_array_equal(Xb, [[1, 2], [1, 3]])
        np.testing.assert_array_equal(predict(Xb, np.array([1.0, 10.0])), [21, 31])
        self.assertEqual(mse(np.array([1.0, 3.0]), np.array([2.0, 5.0])), 2.5)

    def test_grad_matches_numerical(self):
        rng = np.random.default_rng(0)
        Xb = add_bias(rng.normal(size=(20, 3)))
        y = rng.normal(size=20)
        w = rng.normal(size=4)
        num = np.zeros(4)
        for i in range(4):
            e = np.zeros(4)
            e[i] = 1e-6
            num[i] = (mse(predict(Xb, w + e), y) - mse(predict(Xb, w - e), y)) / 2e-6
        np.testing.assert_allclose(mse_grad(Xb, y, w), num, rtol=1e-5)

    def test_r2(self):
        y = np.array([1.0, 2.0, 3.0])
        self.assertEqual(r2(y, y), 1.0)
        self.assertEqual(r2(np.full(3, 2.0), y), 0.0)


class TestFit(unittest.TestCase):
    def test_recovers_an_exact_line(self):
        X = np.linspace(0, 1, 30)[:, None]
        Xb = add_bias(X)
        y = 3 - 2 * X[:, 0]
        np.testing.assert_allclose(fit_closed_form(Xb, y), [3, -2], atol=1e-10)
        w, losses = fit_gd(Xb, y, lr=0.5, steps=3000)
        np.testing.assert_allclose(w, [3, -2], atol=1e-4)
        self.assertTrue(all(a >= b for a, b in zip(losses, losses[1:])))

    def test_sales(self):
        X, y = year()
        w = fit_closed_form(add_bias(X), y)
        np.testing.assert_allclose(w[1:], TRUE_W[1:], atol=4)  # close to the simulation's numbers
        self.assertGreater(r2(predict(add_bias(X), w), y), 0.8)

    def test_gd_matches_closed_form_on_standardized_features(self):
        X, y = year()
        Xb = add_bias(standardize(X))
        w_gd, _ = fit_gd(Xb, y, lr=0.1, steps=2000)
        np.testing.assert_allclose(w_gd, fit_closed_form(Xb, y), atol=1e-3)
