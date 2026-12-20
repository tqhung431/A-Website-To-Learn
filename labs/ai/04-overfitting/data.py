"""Given: 30 noisy points from a smooth curve, and 200 more from the same curve to judge on.

x is in [-1, 1] (for example the hour of the day, rescaled); y = 1.5 x^3 - x + 0.3 + noise.
"""
import numpy as np


def curve(x):
    return 1.5 * x**3 - x + 0.3


def points(n, seed, noise=0.15):
    rng = np.random.default_rng(seed)
    x = np.sort(rng.uniform(-1, 1, n))
    return x, curve(x) + rng.normal(0, noise, n)


def small():
    """The 30 points you have."""
    return points(30, seed=5)


def fresh():
    """200 points the model never sees while it is chosen: stand-ins for tomorrow's data."""
    return points(200, seed=6)
