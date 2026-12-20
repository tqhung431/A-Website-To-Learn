"""k-NN on customers, with and without standardizing, and the cost of a Python loop."""
import time

import numpy as np

from arrays import knn_predict, pairwise_sq_dists, standardize
from data import NAMES, customers

Xtr, ytr = customers(100, seed=3)
Xte, yte = customers(100, seed=4)
raw = (knn_predict(Xtr, ytr, Xte, 7) == yte).mean()
Ztr, mean, std = standardize(Xtr)
scaled = (knn_predict(Ztr, ytr, (Xte - mean) / std, 7) == yte).mean()
print("k-NN, k = 7, 300 customers to test")
print(f"  raw features            accuracy {raw:.1%}   (distances are almost only the bill: dong dwarf hours)")
print(f"  standardized features   accuracy {scaled:.1%}")
for k in (1, 3, 15, 51):
    acc = (knn_predict(Ztr, ytr, (Xte - mean) / std, k) == yte).mean()
    print(f"  k = {k:2d}                  accuracy {acc:.1%}")
new = np.array([[7.0, 40_000.0], [16.0, 100_000.0]])
for row, p in zip(new, knn_predict(Ztr, ytr, (new - mean) / std, 7)):
    print(f"  a customer at {row[0]:.0f}h spending {row[1]:,.0f} dong: probably {NAMES[p]}")

rng = np.random.default_rng(0)
A, B = rng.normal(size=(400, 16)), rng.normal(size=(400, 16))
t = time.perf_counter()
pairwise_sq_dists(A, B)
fast = time.perf_counter() - t
t = time.perf_counter()
[[((a - b) ** 2).sum() for b in B] for a in A]
slow = time.perf_counter() - t
print(f"\n400 x 400 distances: numpy {fast * 1000:.1f} ms, Python loops {slow * 1000:.0f} ms")
