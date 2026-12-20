"""Given: three interleaved spirals in the plane, one class each. No straight line separates them."""
import numpy as np


def spiral(n_per_class=100, seed=0, noise=0.2):
    rng = np.random.default_rng(seed)
    X, y = [], []
    for c in range(3):
        r = np.linspace(0.0, 1.0, n_per_class)
        t = np.linspace(c * 4.0, (c + 1) * 4.0, n_per_class) + rng.normal(0, noise, n_per_class)
        X.append(np.column_stack([r * np.sin(t), r * np.cos(t)]))
        y.append(np.full(n_per_class, c))
    return np.vstack(X), np.concatenate(y)
