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
    X = np.asarray(X, dtype=float)
    mean = X.mean(axis=0)
    std = X.std(axis=0)
    std = np.where(std == 0, 1.0, std)
    return (X - mean) / std, mean, std


def pairwise_sq_dists(A, B):
    """Squared Euclidean distance between every row of A (n, d) and every row of B (m, d): shape (n, m).

    Use ||a - b||^2 = ||a||^2 + ||b||^2 - 2 a.b, so the work is one matrix product, and clip the
    tiny negative values that rounding can produce to 0.
    """
    A = np.asarray(A, dtype=float)
    B = np.asarray(B, dtype=float)
    a2 = (A**2).sum(axis=1)[:, None]
    b2 = (B**2).sum(axis=1)[None, :]
    return np.maximum(a2 + b2 - 2 * A @ B.T, 0.0)


def softmax(Z, axis=-1):
    """exp(z) / sum(exp(z)) along axis, without overflow for large z (e.g. 1000)."""
    Z = np.asarray(Z, dtype=float)
    E = np.exp(Z - Z.max(axis=axis, keepdims=True))
    return E / E.sum(axis=axis, keepdims=True)


def one_hot(y, k):
    """Labels y (n,) with values 0..k-1 as an (n, k) matrix of 0.0 and 1.0."""
    return np.eye(k)[np.asarray(y)]


def minibatches(n, batch_size, rng):
    """Split indices 0..n-1, shuffled by rng (np.random.Generator), into batches.

    Returns a list of index arrays: every index exactly once, all of size batch_size except
    perhaps the last one.
    """
    idx = rng.permutation(n)
    return [idx[i : i + batch_size] for i in range(0, n, batch_size)]


def knn_predict(X_train, y_train, X, k):
    """k-nearest neighbours: the most common label among the k closest training rows of each row of X.

    A tie between labels goes to the smallest label. Returns an int array of shape (len(X),).
    """
    y_train = np.asarray(y_train)
    D = pairwise_sq_dists(X, X_train)
    near = np.argsort(D, axis=1, kind="stable")[:, :k]
    labels = y_train[near]
    n_classes = int(y_train.max()) + 1
    return np.array([np.bincount(row, minlength=n_classes).argmax() for row in labels])
