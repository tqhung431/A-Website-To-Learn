"""Lab 1.1: vectors and going downhill.

cosine_similarity is the "how alike are two vectors" of Module 5; numerical_grad and
gradient_descent are what every training loop in this track does, written once by hand.
"""
import numpy as np


def cosine_similarity(a, b):
    """cos of the angle between vectors a and b: a.b / (|a| |b|), from -1 to 1.

    Raise ValueError when either vector is all zeros (it has no direction).
    """
    # TODO: np.dot(a, b) / (np.linalg.norm(a) * np.linalg.norm(b)), after the zero check.
    raise NotImplementedError("cosine_similarity")


def numerical_grad(f, x, eps=1e-5):
    """Gradient of f (vector -> number) at x, estimated with central differences.

    Component i is (f(x + eps e_i) - f(x - eps e_i)) / (2 eps), where e_i is 1 at position i.
    """
    # TODO: loop over the components; copy x, add eps to component i, evaluate, subtract eps, evaluate.
    # Work on float copies so the caller's x is never changed.
    raise NotImplementedError("numerical_grad")


def gradient_descent(grad, x0, lr, steps):
    """Take `steps` steps x <- x - lr * grad(x) from x0.

    Returns the path: an array of shape (steps + 1, d) whose first row is x0. Stop early (and
    return the path so far) as soon as x is no longer finite: the steps are too large and x diverged.
    """
    # TODO: keep a list of points; append x.copy() after every step; check np.isfinite(x).all().
    raise NotImplementedError("gradient_descent")


def momentum_descent(grad, x0, lr, beta, steps):
    """Gradient descent with momentum: v <- beta * v + grad(x); x <- x - lr * v (v starts at 0).

    Same return value and early stop as gradient_descent.
    """
    # TODO: like gradient_descent, with a velocity v that remembers the earlier gradients.
    raise NotImplementedError("momentum_descent")
