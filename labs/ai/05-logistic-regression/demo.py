"""Train on 3 000 orders, look at the weights and at what 'accuracy' hides."""
import numpy as np

from data import FEATURES, split
from logreg import bce, fit, predict, predict_proba
from scaling import Scaler

(X, y), (Xt, yt) = split()
scale = Scaler(X)
w, losses = fit(scale(X), y)
print(f"train: {len(y)} orders, {y.mean():.1%} no-shows   test: {len(yt)} orders, {yt.mean():.1%} no-shows")
print(f"loss (bce): {losses[0]:.3f} at the start, {losses[-1]:.3f} after {len(losses)} steps")
print("\n  feature (standardized)  weight   odds x per 1 sd")
for name, v in zip(FEATURES, w[1:]):
    print(f"  {name:<22} {v:+6.2f}   {np.exp(v):5.2f}")
p = predict_proba(scale(Xt), w)
print(f"\ntest bce {bce(p, yt):.3f}   always the base rate {bce(np.full(len(yt), y.mean()), yt):.3f}")
for t in (0.5, 0.3, 0.15):
    pred = predict(scale(Xt), w, t)
    caught = ((pred == 1) & (yt == 1)).sum()
    print(f"threshold {t:4}: accuracy {(pred == yt).mean():.1%}, flags {int(pred.sum()):4d} orders, "
          f"catches {caught} of {int(yt.sum())} no-shows")
print(f"'nobody is a no-show': accuracy {(yt == 0).mean():.1%}, catches 0")
