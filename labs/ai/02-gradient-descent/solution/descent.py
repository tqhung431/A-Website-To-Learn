"""Lab 1.1: vectors and going downhill.

cosine_similarity is the "how alike are two vectors" of Module 5; numerical_grad and
gradient_descent are what every training loop in this track does, written once by hand.
"""
import numpy as np


def cosine_similarity(a, b):
    """cos of the angle between vectors a and b: a.b / (|a| |b|), from -1 to 1.

    Raise ValueError when either vector is all zeros (it has no direction).
    """
    a = np.asarray(a, dtype=float)
    b = np.asarray(b, dtype=float)
    na, nb = np.linalg.norm(a), np.linalg.norm(b)
    if na == 0 or nb == 0:
        raise ValueError("a zero vector has no direction")
    return float(np.dot(a, b) / (na * nb))


def numerical_grad(f, x, eps=1e-5):
    """Gradient of f (vector -> number) at x, estimated with central differences.

    Component i is (f(x + eps e_i) - f(x - eps e_i)) / (2 eps), where e_i is 1 at position i.
    """
    x = np.asarray(x, dtype=float)
    g = np.zeros_like(x)
    for i in range(x.size):
        xp = x.copy()
        xm = x.copy()
        xp.flat[i] += eps
        xm.flat[i] -= eps
        g.flat[i] = (f(xp) - f(xm)) / (2 * eps)
    return g


def gradient_descent(grad, x0, lr, steps):
    """Take `steps` steps x <- x - lr * grad(x) from x0.

    Returns the path: an array of shape (steps + 1, d) whose first row is x0. Stop early (and
    return the path so far) as soon as x is no longer finite: the steps are too large and x diverged.
    """
    x = np.asarray(x0, dtype=float).copy()
    path = [x.copy()]
    for _ in range(steps):
        with np.errstate(over="ignore", invalid="ignore"):
            x = x - lr * grad(x)
        path.append(x.copy())
        if not np.isfinite(x).all():
            break
    return np.array(path)


def momentum_descent(grad, x0, lr, beta, steps):
    """Gradient descent with momentum: v <- beta * v + grad(x); x <- x - lr * v (v starts at 0).

    Same return value and early stop as gradient_descent.
    """
    x = np.asarray(x0, dtype=float).copy()
    v = np.zeros_like(x)
    path = [x.copy()]
    for _ in range(steps):
        with np.errstate(over="ignore", invalid="ignore"):
            v = beta * v + grad(x)
            x = x - lr * v
        path.append(x.copy())
        if not np.isfinite(x).all():
            break
    return np.array(path)
