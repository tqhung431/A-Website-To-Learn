import unittest

import numpy as np

from bowls import START, narrow, narrow_grad, round_bowl, round_grad
from descent import cosine_similarity, gradient_descent, momentum_descent, numerical_grad


class TestVectors(unittest.TestCase):
    def test_cosine(self):
        self.assertAlmostEqual(cosine_similarity([1, 0], [0, 3]), 0.0)
        self.assertAlmostEqual(cosine_similarity([1, 2], [2, 4]), 1.0)
        self.assertAlmostEqual(cosine_similarity([1, 2], [-1, -2]), -1.0)
        self.assertAlmostEqual(cosine_similarity([1, 1], [1, 0]), 1 / np.sqrt(2))
        with self.assertRaises(ValueError):
            cosine_similarity([0, 0], [1, 2])


class TestGradient(unittest.TestCase):
    def test_numerical_grad(self):
        x = np.array([1.5, -2.0])
        np.testing.assert_allclose(numerical_grad(narrow, x), narrow_grad(x), rtol=1e-6)
        f = lambda v: np.sin(v[0]) * v[1] ** 3 + np.exp(v[2])
        v = np.array([0.3, 1.2, -0.5])
        want = [np.cos(0.3) * 1.2**3, 3 * np.sin(0.3) * 1.2**2, np.exp(-0.5)]
        np.testing.assert_allclose(numerical_grad(f, v), want, rtol=1e-6)
        np.testing.assert_array_equal(x, [1.5, -2.0])  # unchanged

    def test_descent_path(self):
        path = gradient_descent(round_grad, START, lr=0.1, steps=3)
        self.assertEqual(path.shape, (4, 2))
        np.testing.assert_allclose(path[0], START)
        np.testing.assert_allclose(path[1], START * 0.8)  # x - 0.1 * 2x
        np.testing.assert_allclose(path[3], START * 0.8**3)

    def test_converges_on_both_bowls(self):
        self.assertLess(round_bowl(gradient_descent(round_grad, START, 0.1, 100)[-1]), 1e-12)
        self.assertLess(narrow(gradient_descent(narrow_grad, START, 0.09, 200)[-1]), 1e-8)

    def test_too_large_a_step_diverges(self):
        # across the valley each step multiplies x1 by (1 - 20 lr): |1 - 20 * 0.11| > 1
        path = gradient_descent(narrow_grad, START, lr=0.11, steps=50)
        self.assertGreater(abs(path[-1][1]), abs(START[1]) * 10)
        path = gradient_descent(narrow_grad, START, lr=1.0, steps=10_000)
        self.assertLess(len(path), 10_001)  # stopped early once x stopped being finite
        self.assertFalse(np.isfinite(path[-1]).all())

    def test_momentum_is_faster_in_the_valley(self):
        plain = gradient_descent(narrow_grad, START, 0.02, 60)[-1]
        mom = momentum_descent(narrow_grad, START, 0.02, 0.8, 60)[-1]
        self.assertLess(narrow(mom), narrow(plain) / 100)
        np.testing.assert_allclose(momentum_descent(round_grad, START, 0.1, 0.0, 5),
                                   gradient_descent(round_grad, START, 0.1, 5))
