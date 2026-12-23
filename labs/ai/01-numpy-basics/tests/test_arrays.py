import unittest

import numpy as np

from arrays import knn_predict, minibatches, one_hot, pairwise_sq_dists, softmax, standardize
from data import customers


class TestArrays(unittest.TestCase):
    def test_standardize(self):
        X = np.array([[1.0, 10.0, 5.0], [3.0, 30.0, 5.0], [5.0, 20.0, 5.0]])
        Z, mean, std = standardize(X)
        np.testing.assert_allclose(Z.mean(axis=0), 0, atol=1e-12)
        np.testing.assert_allclose(Z.std(axis=0), [1, 1, 0], atol=1e-12)
        np.testing.assert_allclose(mean, [3, 20, 5])
        np.testing.assert_allclose(std, [np.sqrt(8 / 3), np.sqrt(200 / 3), 1])
        self.assertFalse(np.isnan(Z).any())

    def test_pairwise_matches_loops(self):
        rng = np.random.default_rng(0)
        A, B = rng.normal(size=(7, 4)), rng.normal(size=(5, 4))
        want = np.array([[((a - b) ** 2).sum() for b in B] for a in A])
        got = pairwise_sq_dists(A, B)
        self.assertEqual(got.shape, (7, 5))
        np.testing.assert_allclose(got, want, atol=1e-10)
        self.assertTrue((pairwise_sq_dists(A, A).diagonal() >= 0).all())
        np.testing.assert_allclose(pairwise_sq_dists(A, A).diagonal(), 0, atol=1e-10)

    def test_softmax(self):
        p = softmax(np.array([1.0, 2.0, 3.0]))
        np.testing.assert_allclose(p, np.exp([1, 2, 3]) / np.exp([1, 2, 3]).sum())
        with np.errstate(over="raise"):
            p = softmax(np.array([[1000.0, 1000.0], [0.0, -1000.0]]))
        np.testing.assert_allclose(p, [[0.5, 0.5], [1.0, 0.0]], atol=1e-12)
        Z = np.array([[1.0, 2.0], [3.0, 5.0]])
        q = softmax(Z, axis=0)
        np.testing.assert_allclose(q.sum(axis=0), [1, 1])
        np.testing.assert_allclose(q, np.exp(Z) / np.exp(Z).sum(axis=0))  # max along the same axis

    def test_one_hot(self):
        np.testing.assert_array_equal(one_hot([2, 0, 1], 3), [[0, 0, 1], [1, 0, 0], [0, 1, 0]])

    def test_minibatches(self):
        bs = minibatches(10, 4, np.random.default_rng(1))
        self.assertEqual([len(b) for b in bs], [4, 4, 2])
        self.assertEqual(sorted(np.concatenate(bs).tolist()), list(range(10)))
        again = minibatches(10, 4, np.random.default_rng(1))
        self.assertTrue(all((a == b).all() for a, b in zip(bs, again)))

    def test_knn_by_hand(self):
        Xt = np.array([[0.0], [1.0], [2.0], [10.0], [11.0]])
        yt = np.array([0, 0, 1, 1, 1])
        np.testing.assert_array_equal(knn_predict(Xt, yt, np.array([[0.2], [10.5], [1.6]]), 3), [0, 1, 0])
        np.testing.assert_array_equal(knn_predict(Xt, yt, np.array([[1.5]]), 2), [0])  # tie: smallest label

    def test_knn_on_customers(self):
        Xtr, ytr = customers(100, seed=3)
        Xte, yte = customers(100, seed=4)
        Ztr, mean, std = standardize(Xtr)
        acc = (knn_predict(Ztr, ytr, (Xte - mean) / std, 7) == yte).mean()
        self.assertGreater(acc, 0.9)
        raw = (knn_predict(Xtr, ytr, Xte, 7) == yte).mean()
        self.assertLess(raw, acc - 0.15)  # without scaling the bill decides alone
