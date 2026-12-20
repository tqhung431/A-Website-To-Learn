"""Train and validation error by polynomial degree, then ridge for a too-flexible model."""
import numpy as np

from data import fresh, small
from selection import choose, fit_ridge, mse, poly_features, predict, train_val_split, validation_curve

x, y = small()
xf, yf = fresh()
tr, va = train_val_split(len(x), 0.3, np.random.default_rng(0))
rows = validation_curve(x, y, range(1, 13), 0.0, tr, va)
print(f"{len(tr)} points to train, {len(va)} to validate, 200 fresh points to check the choice\n")
print("  degree   train mse   val mse   fresh mse")
for d, a, b in rows:
    w = fit_ridge(poly_features(x[tr], d), y[tr], 0.0)
    print(f"  {d:6d}   {a:9.4f}   {b:7.4f}   {mse(predict(poly_features(xf, d), w), yf):9.4f}")
print(f"\nvalidation picks degree {choose(rows)}  (the curve behind the data is a cubic)")
print("\ndegree 12 with ridge:")
print("     lambda   val mse   largest |w|")
for lam in (0.0, 1e-4, 1e-3, 1e-2, 1e-1, 1.0):
    w = fit_ridge(poly_features(x[tr], 12), y[tr], lam)
    print(f"  {lam:9.0e}   {mse(predict(poly_features(x[va], 12), w), y[va]):7.4f}   {np.abs(w[1:]).max():11.1f}")
