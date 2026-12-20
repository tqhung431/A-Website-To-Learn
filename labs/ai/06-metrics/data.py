"""Given: 2 000 test orders with the true label (1 = no-show) and the no-show probability that a
model like Lab 3.1's gave each one. Simulated; about 6 % are no-shows."""
import numpy as np


def scored_orders(seed=31):
    rng = np.random.default_rng(seed)
    y = (rng.random(2000) < 0.06).astype(int)
    z = -3.2 + 1.9 * y + rng.normal(0, 1.0, 2000)
    return y, np.round(1 / (1 + np.exp(-z)), 4)
