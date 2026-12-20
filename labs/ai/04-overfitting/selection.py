"""Lab 2.2: overfitting, a validation set and ridge regularisation.

A polynomial of degree 12 through 30 points fits them almost perfectly and predicts badly.
A validation set shows it; a penalty on large weights (ridge) tames it.
"""
import numpy as np


def poly_features(x, degree):
    """Columns x, x^2, ..., x^degree of the 1-D array x: shape (len(x), degree). No bias column."""
    # TODO: np.column_stack([x**p for p in range(1, degree + 1)]) (np.vander also works).
    raise NotImplementedError("poly_features")


def train_val_split(n, val_fraction, rng):
    """Shuffle 0..n-1 with rng; the first round(n * val_fraction) indices are the validation set.

    Returns (train_idx, val_idx).
    """
    raise NotImplementedError("train_val_split")


def fit_ridge(X, y, lam):
    """Least squares with an L2 penalty: minimise |Xb w - y|^2 + lam * |w[1:]|^2.

    Xb is X with a ones column in front (added here). The bias w[0] is not penalised.
    Solve (Xb.T Xb + lam * P) w = Xb.T y, where P is the identity with P[0, 0] = 0.
    """
    # TODO: build Xb, P = np.eye(d + 1) with P[0, 0] = 0, then np.linalg.solve(...).
    # With lam = 0 this is ordinary least squares.
    raise NotImplementedError("fit_ridge")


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
    # TODO: for each degree build poly_features(x, degree), fit_ridge on the train rows, and
    # compute mse on the train rows and on the validation rows.
    raise NotImplementedError("validation_curve")


def choose(curve_rows):
    """The degree with the smallest validation mse (the first one on a tie)."""
    raise NotImplementedError("choose")
