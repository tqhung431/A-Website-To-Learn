"""Lab 2.1: linear regression, trained twice: by gradient descent and by a formula.

The model is y_hat = X_b @ w, where X_b is X with a column of ones in front (the bias):
w[0] is the prediction when every feature is 0, w[j] is how much one unit of feature j adds.
"""
import numpy as np


def add_bias(X):
    """X (n, d) with a column of ones in front: shape (n, d + 1)."""
    X = np.asarray(X, dtype=float)
    return np.column_stack([np.ones(len(X)), X])


def predict(Xb, w):
    """Predictions for the rows of Xb (already with the bias column)."""
    return Xb @ w


def mse(y_hat, y):
    """Mean squared error: the average of (y_hat - y)^2."""
    return float(np.mean((np.asarray(y_hat) - np.asarray(y)) ** 2))


def mse_grad(Xb, y, w):
    """Gradient of mse(predict(Xb, w), y) with respect to w: (2 / n) * Xb.T @ (Xb @ w - y)."""
    return (2.0 / len(y)) * Xb.T @ (Xb @ w - y)


def fit_gd(Xb, y, lr=0.1, steps=2000):
    """Fit w by gradient descent from w = 0. Returns (w, losses) with the loss before every step.

    Works well only when the features are on similar scales (standardize them first).
    """
    w = np.zeros(Xb.shape[1])
    losses = []
    for _ in range(steps):
        losses.append(mse(predict(Xb, w), y))
        w = w - lr * mse_grad(Xb, y, w)
    return w, losses


def fit_closed_form(Xb, y):
    """The w with the smallest mse, in one step: solve the least squares problem Xb w = y.

    Use np.linalg.lstsq (more robust than inverting Xb.T @ Xb yourself).
    """
    return np.linalg.lstsq(Xb, y, rcond=None)[0]


def r2(y_hat, y):
    """Coefficient of determination: 1 - SS_res / SS_tot.

    1 means perfect predictions; 0 means no better than always predicting the mean of y.
    """
    y = np.asarray(y, dtype=float)
    ss_res = np.sum((y - y_hat) ** 2)
    ss_tot = np.sum((y - y.mean()) ** 2)
    return float(1 - ss_res / ss_tot)
