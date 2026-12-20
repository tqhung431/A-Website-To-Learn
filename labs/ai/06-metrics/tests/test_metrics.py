import itertools
import unittest

import numpy as np

from data import scored_orders
from metrics import confusion, precision_recall_f1, roc_auc, threshold_for_recall


class TestMetrics(unittest.TestCase):
    def test_confusion_by_hand(self):
        y = [1, 1, 1, 0, 0, 0, 0, 0]
        p = [1, 1, 0, 1, 0, 0, 0, 0]
        self.assertEqual(confusion(y, p), (2, 1, 1, 4))
        pr, rc, f1 = precision_recall_f1(y, p)
        self.assertAlmostEqual(pr, 2 / 3)
        self.assertAlmostEqual(rc, 2 / 3)
        self.assertAlmostEqual(f1, 2 / 3)

    def test_zero_denominators(self):
        self.assertEqual(precision_recall_f1([1, 0, 0], [0, 0, 0]), (0.0, 0.0, 0.0))

    def test_always_no_is_accurate_and_useless(self):
        y, _ = scored_orders()
        never = np.zeros_like(y)
        tp, fp, fn, tn = confusion(y, never)
        self.assertGreater((tp + tn) / len(y), 0.9)
        self.assertEqual(precision_recall_f1(y, never)[1], 0.0)

    def test_threshold_for_recall(self):
        y = np.array([1, 0, 1, 0, 1, 0, 1, 0, 1, 0])
        s = np.array([0.9, 0.8, 0.7, 0.6, 0.5, 0.45, 0.3, 0.2, 0.1, 0.05])
        self.assertEqual(threshold_for_recall(y, s, 0.6), 0.5)  # 3 of 5 positives
        self.assertEqual(threshold_for_recall(y, s, 0.61), 0.3)
        self.assertEqual(threshold_for_recall(y, s, 1.0), 0.1)
        y2, s2 = scored_orders()
        t = threshold_for_recall(y2, s2, 0.8)
        self.assertGreaterEqual(precision_recall_f1(y2, s2 >= t)[1], 0.8)
        higher = s2[s2 > t].min()
        self.assertLess(precision_recall_f1(y2, s2 >= higher)[1], 0.8)

    def test_auc_matches_all_pairs(self):
        rng = np.random.default_rng(2)
        y = (rng.random(60) < 0.3).astype(int)
        s = np.round(rng.random(60) + 0.3 * y, 1)  # rounding makes many ties
        pos, neg = s[y == 1], s[y == 0]
        want = np.mean([1.0 if a > b else 0.5 if a == b else 0.0 for a, b in itertools.product(pos, neg)])
        self.assertAlmostEqual(roc_auc(y, s), want)
        self.assertEqual(roc_auc([0, 0, 1, 1], [0.1, 0.2, 0.3, 0.4]), 1.0)
        self.assertEqual(roc_auc([0, 1], [0.5, 0.5]), 0.5)
