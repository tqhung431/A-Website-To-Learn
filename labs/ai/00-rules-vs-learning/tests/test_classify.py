import math
import unittest

from classify import accuracy, nb_classify, rule_classify, tokenize, train_naive_bayes
from data import train_test


class TestRule(unittest.TestCase):
    def test_tokenize(self):
        self.assertEqual(tokenize("Cà phê NGON, sẽ quay lại!"), ["cà", "phê", "ngon", "sẽ", "quay", "lại"])
        self.assertEqual(tokenize("  :) "), [])

    def test_rule(self):
        self.assertEqual(rule_classify("Cà phê ngon"), 1)
        self.assertEqual(rule_classify("Trà nhạt, giao chậm"), 0)
        self.assertEqual(rule_classify("Cà phê không ngon"), 0)
        self.assertEqual(rule_classify("Ngon nhưng giao chậm"), 1)  # a tie counts as positive
        self.assertEqual(rule_classify("Đợi gần nửa tiếng"), 1)  # no known word: the rule cannot tell

    def test_accuracy(self):
        self.assertEqual(accuracy([1, 0, 1, 1], [1, 1, 1, 0]), 0.5)
        with self.assertRaises(ValueError):
            accuracy([1], [1, 0])
        with self.assertRaises(ValueError):
            accuracy([], [])


class TestNaiveBayes(unittest.TestCase):
    def test_scores_by_hand(self):
        m = train_naive_bayes(["ngon ngon", "dở", "ngon"], [1, 0, 1])
        # V = 2, positive: 3 words (ngon 3), negative: 1 word (dở 1)
        self.assertAlmostEqual(m["scores"]["ngon"], math.log(4 / 5) - math.log(1 / 3))
        self.assertAlmostEqual(m["scores"]["dở"], math.log(1 / 5) - math.log(2 / 3))
        self.assertAlmostEqual(m["prior"], math.log(2))
        self.assertEqual(nb_classify("ngon", m), 1)
        self.assertEqual(nb_classify("dở", m), 0)
        self.assertEqual(nb_classify("chưa thấy bao giờ", m), 1)  # only the prior

    def test_learned_beats_the_rule(self):
        train, test = train_test()
        m = train_naive_bayes([t for t, _ in train], [y for _, y in train])
        labels = [y for _, y in test]
        rule = accuracy([rule_classify(t) for t, _ in test], labels)
        learned = accuracy([nb_classify(t, m) for t, _ in test], labels)
        self.assertGreater(learned, 0.87)
        self.assertGreater(learned, rule + 0.08)

    def test_learns_words_nobody_listed(self):
        train, _ = train_test()
        m = train_naive_bayes([t for t, _ in train], [y for _, y in train])
        self.assertGreater(m["scores"]["quay"], 0)  # "sẽ quay lại" is mostly positive
        self.assertLess(m["scores"]["đợi"], 0)
