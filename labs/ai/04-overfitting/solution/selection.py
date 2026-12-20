"""Lab 2.2: overfitting, a validation set and ridge regularisation.

A polynomial of degree 12 through 30 points fits them almost perfectly and predicts badly.
A validation set shows it; a penalty on large weights (ridge) tames it.
"""
import numpy as np


def poly_features(x, degree):
    """Columns x, x^2, ..., x^degree of the 1-D array x: shape (len(x), degree). No bias column."""
    x = np.asarray(x, dtype=float)
    return np.column_stack([x**p for p in range(1, degree + 1)])


def train_val_split(n, val_fraction, rng):
    """Shuffle 0..n-1 with rng; the first round(n * val_fraction) indices are the validation set.

    Returns (train_idx, val_idx).
    """
    idx = rng.permutation(n)
    k = int(round(n * val_fraction))
    return idx[k:], idx[:k]


def fit_ridge(X, y, lam):
    """Least squares with an L2 penalty: minimise |Xb w - y|^2 + lam * |w[1:]|^2.

    Xb is X with a ones column in front (added here). The bias w[0] is not penalised.
    Solve (Xb.T Xb + lam * P) w = Xb.T y, where P is the identity with P[0, 0] = 0.
    """
    Xb = np.column_stack([np.ones(len(X)), X])
    P = np.eye(Xb.shape[1])
    P[0, 0] = 0.0
    return np.linalg.solve(Xb.T @ Xb + lam * P, Xb.T @ y)


def predict(X, w):
    """Given: predictions of a model from fit_ridge."""
    return w[0] + np.asarray(X) @ w[1:]


def mse(y_hat, y):
    """Given."""
    return float(np.mean((y_hat - y) ** 2))


def validation_curve(x, y, degrees, lam, train_idx, val_idx):
    """For every degree: fit on the training points, measure on both sets.

    Returns a list of (degree, train_mse, val_mse).
    """
    out = []
    for d in degrees:
        F = poly_features(x, d)
        w = fit_ridge(F[train_idx], y[train_idx], lam)
        out.append((d, mse(predict(F[train_idx], w), y[train_idx]), mse(predict(F[val_idx], w), y[val_idx])))
    return out


def choose(curve_rows):
    """The degree with the smallest validation mse (the first one on a tie)."""
    return min(curve_rows, key=lambda r: r[2])[0]
