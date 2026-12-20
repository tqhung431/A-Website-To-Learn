"""Lab 3.1: logistic regression, the linear model for yes/no questions.

p = sigmoid(Xb @ w) is a probability between 0 and 1. Training minimises binary cross-entropy:
a confident wrong answer (p = 0.99 for a 0) costs much more than an unsure one.
"""
import numpy as np


def sigmoid(z):
    """1 / (1 + exp(-z)), without overflow warnings for very large or very small z.

    For z >= 0 use 1 / (1 + exp(-z)); for z < 0 the same value is exp(z) / (1 + exp(z)).
    """
    z = np.asarray(z, dtype=float)
    e = np.exp(-np.abs(z))
    return np.where(z >= 0, 1 / (1 + e), e / (1 + e))


def bce(p, y, eps=1e-12):
    """Mean binary cross-entropy: -mean(y log p + (1 - y) log(1 - p)), with p clipped to [eps, 1 - eps]."""
    p = np.clip(p, eps, 1 - eps)
    return float(-np.mean(y * np.log(p) + (1 - y) * np.log(1 - p)))


def bce_grad(Xb, y, w, l2=0.0):
    """Gradient of bce(sigmoid(Xb @ w), y) + (l2 / 2) * |w[1:]|^2 with respect to w.

    The cross-entropy part is Xb.T @ (p - y) / n: the same shape as linear regression's gradient.
    """
    p = sigmoid(Xb @ w)
    g = Xb.T @ (p - y) / len(y)
    reg = l2 * w
    reg[0] = 0.0
    return g + reg


def fit(Xb, y, lr=0.5, steps=3000, l2=0.0):
    """Gradient descent from w = 0. Returns (w, losses) with the bce before every step."""
    w = np.zeros(Xb.shape[1])
    losses = []
    for _ in range(steps):
        losses.append(bce(sigmoid(Xb @ w), y))
        w = w - lr * bce_grad(Xb, y, w, l2)
    return w, losses


def predict_proba(Xb, w):
    """Probability of class 1 for every row."""
    return sigmoid(Xb @ w)


def predict(Xb, w, threshold=0.5):
    """1 where the probability is at least threshold, else 0 (as floats)."""
    return (predict_proba(Xb, w) >= threshold).astype(float)
