"""Lab 3.2: measuring a classifier when one class is rare.

With 6 % no-shows, a model that always says "comes" is 94 % accurate and useless. Precision,
recall and the ROC AUC say what accuracy hides.
"""
import numpy as np


def confusion(y_true, y_pred):
    """(tp, fp, fn, tn) as ints, for labels 0/1. Positive means 1."""
    # TODO: count the four combinations of (y_pred, y_true) with boolean masks and .sum().
    raise NotImplementedError("confusion")


def precision_recall_f1(y_true, y_pred):
    """(precision, recall, f1). A ratio whose denominator is 0 is defined as 0.0.

    precision = tp / (tp + fp): of the orders flagged, how many really were no-shows
    recall    = tp / (tp + fn): of the real no-shows, how many were flagged
    f1        = 2 p r / (p + r)
    """
    raise NotImplementedError("precision_recall_f1")


def threshold_for_recall(y_true, scores, target):
    """The highest threshold t such that predicting 1 for score >= t reaches recall >= target.

    Only the scores themselves need to be tried as thresholds.
    """
    # TODO: sort the scores of the positives in decreasing order; you need at least
    # k = ceil(target * number of positives) of them at or above t, so t is the k-th largest one.
    # (Use math.ceil on target * n with a little care: round(target * n, 9) avoids 0.8 * 10 = 8.000000001.)
    raise NotImplementedError("threshold_for_recall")


def roc_auc(y_true, scores):
    """Probability that a random positive gets a higher score than a random negative (a tie counts 1/2).

    Compute it with ranks, not with all pairs: give every score its rank (1 = smallest; tied scores
    share the average of their ranks), then
        auc = (sum of the ranks of the positives - P (P + 1) / 2) / (P * N).
    """
    # TODO: order = np.argsort(scores, kind="mergesort"); walk the sorted scores, and for every run
    # of equal scores assign the average rank of the run. Then apply the formula.
    raise NotImplementedError("roc_auc")
