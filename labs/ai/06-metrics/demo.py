"""Accuracy against precision and recall, threshold by threshold."""
import numpy as np

from data import scored_orders
from metrics import confusion, precision_recall_f1, roc_auc, threshold_for_recall

y, s = scored_orders()
print(f"{len(y)} orders, {y.sum()} no-shows ({y.mean():.1%}), ROC AUC of the model {roc_auc(y, s):.3f}\n")
print("  threshold  flagged  accuracy  precision  recall    f1")
for t in (0.5, 0.3, 0.2, 0.1, 0.05):
    pred = s >= t
    tp, fp, fn, tn = confusion(y, pred)
    p, r, f = precision_recall_f1(y, pred)
    print(f"  {t:9.2f}  {int(pred.sum()):7d}  {(tp + tn) / len(y):8.1%}  {p:9.1%}  {r:6.1%}  {f:5.2f}")
print(f"  {'never':>9}  {0:7d}  {(y == 0).mean():8.1%}  {0:9.1%}  {0:6.1%}  {0:5.2f}")
t = threshold_for_recall(y, s, 0.8)
tp, fp, fn, tn = confusion(y, s >= t)
print(f"\nto catch 80 % of no-shows: threshold {t}, flags {tp + fp} orders, {tp} of them real "
      f"(precision {tp / (tp + fp):.0%})")
print(f"random scores: ROC AUC {roc_auc(y, np.random.default_rng(0).random(len(y))):.3f}")
