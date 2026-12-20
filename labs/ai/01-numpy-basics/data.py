"""Given: two features of Cà phê Mây customers and the drink group they order most.

Feature 0: hour of the usual visit (6.0 to 21.0); feature 1: average bill in dong (about 20 000
to 130 000). Label: 0 coffee, 1 tea, 2 cake with a drink. Simulated, with overlap between groups.
"""
import numpy as np

CENTRES = np.array([[7.5, 45_000.0], [15.0, 50_000.0], [16.0, 95_000.0]])
SPREAD = np.array([[1.5, 10_000.0], [2.0, 10_000.0], [2.0, 12_000.0]])
NAMES = ["cà phê", "trà", "bánh + nước"]


def customers(n_per_class, seed):
    rng = np.random.default_rng(seed)
    X = np.vstack([rng.normal(c, s, size=(n_per_class, 2)) for c, s in zip(CENTRES, SPREAD)])
    y = np.repeat(np.arange(3), n_per_class)
    return X, y
