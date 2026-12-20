"""Lab 2.1: linear regression, trained twice: by gradient descent and by a formula.

The model is y_hat = X_b @ w, where X_b is X with a column of ones in front (the bias):
w[0] is the prediction when every feature is 0, w[j] is how much one unit of feature j adds.
"""
import numpy as np


def add_bias(X):
    """X (n, d) with a column of ones in front: shape (n, d + 1)."""
    # TODO: np.column_stack([np.ones(len(X)), X]) (or np.hstack).
    raise NotImplementedError("add_bias")


def predict(Xb, w):
    """Predictions for the rows of Xb (already with the bias column)."""
    # TODO: one matrix-vector product.
    raise NotImplementedError("predict")


def mse(y_hat, y):
    """Mean squared error: the average of (y_hat - y)^2."""
    raise NotImplementedError("mse")


def mse_grad(Xb, y, w):
    """Gradient of mse(predict(Xb, w), y) with respect to w: (2 / n) * Xb.T @ (Xb @ w - y)."""
    # TODO: the formula above; the residual Xb @ w - y has shape (n,), the result shape (d + 1,).
    raise NotImplementedError("mse_grad")


def fit_gd(Xb, y, lr=0.1, steps=2000):
    """Fit w by gradient descent from w = 0. Returns (w, losses) with the loss before every step.

    Works well only when the features are on similar scales (standardize them first).
    """
    # TODO: w = np.zeros(Xb.shape[1]); repeat: record mse, then w -= lr * mse_grad(...).
    raise NotImplementedError("fit_gd")


def fit_closed_form(Xb, y):
    """The w with the smallest mse, in one step: solve the least squares problem Xb w = y.

    Use np.linalg.lstsq (more robust than inverting Xb.T @ Xb yourself).
    """
    # TODO: np.linalg.lstsq(Xb, y, rcond=None)[0].
    raise NotImplementedError("fit_closed_form")


def r2(y_hat, y):
    """Coefficient of determination: 1 - SS_res / SS_tot.

    1 means perfect predictions; 0 means no better than always predicting the mean of y.
    """
    # TODO: SS_res = sum((y - y_hat)^2), SS_tot = sum((y - mean(y))^2).
    raise NotImplementedError("r2")
