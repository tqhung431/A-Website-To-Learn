"""What the model learns from a year of sales, and why gradient descent wants scaled features."""
import numpy as np

from data import FEATURES, TRUE_W, year
from linreg import add_bias, fit_closed_form, fit_gd, mse, predict, r2

X, y = year()
w = fit_closed_form(add_bias(X), y)
print(f"365 days, {y.min():.0f} to {y.max():.0f} cups a day, mean {y.mean():.0f}")
print("\n  feature              learned   (simulation)")
print(f"  {'bias':<18} {w[0]:8.1f}   ({TRUE_W[0]:.0f})")
for name, a, b in zip(FEATURES, w[1:], TRUE_W[1:]):
    print(f"  {name:<18} {a:+8.1f}   ({b:+.0f})")
yh = predict(add_bias(X), w)
print(f"\n  R^2 {r2(yh, y):.3f}   RMSE {np.sqrt(mse(yh, y)):.1f} cups")
print(f"  a hot (34 °C) rainy Saturday with a promotion: {predict(add_bias([[34, 1, 1, 1]]), w)[0]:.0f} cups")

Z = (X - X.mean(axis=0)) / X.std(axis=0)
_, raw = fit_gd(add_bias(X), y, lr=0.001, steps=50)
_, scaled = fit_gd(add_bias(Z), y, lr=0.1, steps=200)
print("\ngradient descent, mse after 1, 10, 50 steps:")
print("  raw features, lr 0.001       ", ", ".join(f"{raw[i]:.3g}" for i in (1, 10, 49)))
print("  standardized features, lr 0.1", ", ".join(f"{scaled[i]:.3g}" for i in (1, 10, 49)))
print(f"  standardized, after 200 steps {scaled[-1]:.1f} (closed form {mse(yh, y):.1f})")
