"""Lab 3.2: measuring a classifier when one class is rare.

With 6 % no-shows, a model that always says "comes" is 94 % accurate and useless. Precision,
recall and the ROC AUC say what accuracy hides.
"""
import numpy as np


def confusion(y_true, y_pred):
    """(tp, fp, fn, tn) as ints, for labels 0/1. Positive means 1."""
    t = np.asarray(y_true).astype(bool)
    p = np.asarray(y_pred).astype(bool)
    return int((p & t).sum()), int((p & ~t).sum()), int((~p & t).sum()), int((~p & ~t).sum())


def precision_recall_f1(y_true, y_pred):
    """(precision, recall, f1). A ratio whose denominator is 0 is defined as 0.0.

    precision = tp / (tp + fp): of the orders flagged, how many really were no-shows
    recall    = tp / (tp + fn): of the real no-shows, how many were flagged
    f1        = 2 p r / (p + r)
    """
    tp, fp, fn, _ = confusion(y_true, y_pred)
    p = tp / (tp + fp) if tp + fp else 0.0
    r = tp / (tp + fn) if tp + fn else 0.0
    f = 2 * p * r / (p + r) if p + r else 0.0
    return p, r, f


def threshold_for_recall(y_true, scores, target):
    """The highest threshold t such that predicting 1 for score >= t reaches recall >= target.

    Only the scores themselves need to be tried as thresholds.
    """
    import math

    pos = np.sort(np.asarray(scores)[np.asarray(y_true) == 1])[::-1]
    k = max(1, math.ceil(round(target * len(pos), 9)))
    return float(pos[k - 1])


def roc_auc(y_true, scores):
    """Probability that a random positive gets a higher score than a random negative (a tie counts 1/2).

    Compute it with ranks, not with all pairs: give every score its rank (1 = smallest; tied scores
    share the average of their ranks), then
        auc = (sum of the ranks of the positives - P (P + 1) / 2) / (P * N).
    """
    y = np.asarray(y_true)
    s = np.asarray(scores, dtype=float)
    order = np.argsort(s, kind="mergesort")
    ranks = np.empty(len(s))
    i = 0
    while i < len(s):
        j = i
        while j + 1 < len(s) and s[order[j + 1]] == s[order[i]]:
            j += 1
        ranks[order[i : j + 1]] = (i + j) / 2 + 1
        i = j + 1
    P = int((y == 1).sum())
    N = len(y) - P
    return float((ranks[y == 1].sum() - P * (P + 1) / 2) / (P * N))
