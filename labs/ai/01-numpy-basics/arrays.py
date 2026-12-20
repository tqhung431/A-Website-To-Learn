"""Lab 0.2: numpy without Python loops, and a first machine learning algorithm (k-NN).

Every function here works on whole arrays at once. A Python loop over rows is not wrong, but
it is 50 to 500 times slower, and every later lab feeds thousands of rows through these ideas.
"""
import numpy as np


def standardize(X):
    """Each column of X (n, d) shifted to mean 0 and scaled to standard deviation 1.

    A column whose standard deviation is 0 becomes all zeros (divide by 1 instead of 0).
    Returns (Z, mean, std): mean and std have shape (d,), so new rows can be scaled the same way.
    """
    # TODO: mean = X.mean(axis=0), std = X.std(axis=0); replace the zeros in std by 1
    # (np.where), then Z = (X - mean) / std. Broadcasting does the rest: (n, d) - (d,) works row by row.
    raise NotImplementedError("standardize")


def pairwise_sq_dists(A, B):
    """Squared Euclidean distance between every row of A (n, d) and every row of B (m, d): shape (n, m).

    Use ||a - b||^2 = ||a||^2 + ||b||^2 - 2 a.b, so the work is one matrix product, and clip the
    tiny negative values that rounding can produce to 0.
    """
    # TODO: a2 = (A**2).sum(axis=1)[:, None] has shape (n, 1), b2 has shape (1, m) after [None, :],
    # and A @ B.T has shape (n, m). Add them up and np.maximum(..., 0).
    raise NotImplementedError("pairwise_sq_dists")


def softmax(Z, axis=-1):
    """exp(z) / sum(exp(z)) along axis, without overflow for large z (e.g. 1000)."""
    # TODO: subtract Z.max(axis=axis, keepdims=True) first: the result does not change, because
    # exp(z - c) / sum(exp(z - c)) = exp(z) / sum(exp(z)), but exp never sees a large number.
    raise NotImplementedError("softmax")


def one_hot(y, k):
    """Labels y (n,) with values 0..k-1 as an (n, k) matrix of 0.0 and 1.0."""
    # TODO: np.eye(k)[y] picks row y[i] of the identity matrix for every i.
    raise NotImplementedError("one_hot")


def minibatches(n, batch_size, rng):
    """Split indices 0..n-1, shuffled by rng (np.random.Generator), into batches.

    Returns a list of index arrays: every index exactly once, all of size batch_size except
    perhaps the last one.
    """
    # TODO: idx = rng.permutation(n), then slices idx[i:i + batch_size] for i in range(0, n, batch_size).
    raise NotImplementedError("minibatches")


def knn_predict(X_train, y_train, X, k):
    """k-nearest neighbours: the most common label among the k closest training rows of each row of X.

    A tie between labels goes to the smallest label. Returns an int array of shape (len(X),).
    """
    # TODO: D = pairwise_sq_dists(X, X_train); np.argsort(D, axis=1, kind="stable")[:, :k] gives the
    # neighbours; their labels are y_train[...]. For the vote, np.bincount(row, minlength=...).argmax()
    # returns the smallest label among the most common ones.
    raise NotImplementedError("knn_predict")
