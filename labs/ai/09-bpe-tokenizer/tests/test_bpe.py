import unittest
from collections import Counter

from bpe import END, decode, encode, encode_word, merge_pair, pair_counts, train, word_counts
from corpus import TEXT

# The classic example of Sennrich et al. (2016): low x5, lower x2, newest x6, widest x3.
TOY = " ".join(["low"] * 5 + ["lower"] * 2 + ["newest"] * 6 + ["widest"] * 3)


class TestPieces(unittest.TestCase):
    def test_pair_counts(self):
        c = pair_counts(word_counts(TOY))
        self.assertEqual(c[("e", "s")], 9)
        self.assertEqual(c[("l", "o")], 7)
        self.assertEqual(c[("w", "e")], 8)
        self.assertEqual(c[("t", END)], 9)

    def test_merge_pair(self):
        words = Counter({("a", "a", "a", END): 2, ("b", "a", "a", END): 1})
        self.assertEqual(merge_pair(words, ("a", "a")), Counter({("aa", "a", END): 2, ("b", "aa", END): 1}))

    def test_train_toy(self):
        self.assertEqual(train(TOY, 6), [("e", "s"), ("es", "t"), ("est", END), ("l", "o"), ("lo", "w"), ("e", "w")])  # tie at 6: ("e", "w") < ("n", "e")

    def test_stops_when_nothing_repeats(self):
        self.assertEqual(train("ab cd", 10), [])


class TestEncode(unittest.TestCase):
    def test_merge_order_matters(self):
        merges = train(TOY, 6)
        self.assertEqual(encode_word("lowest", merges), ["low", "est" + END])
        self.assertEqual(encode_word("newer", merges), ["n", "ew", "e", "r", END])
        self.assertEqual(encode_word("xyz", merges), ["x", "y", "z", END])  # never unknown

    def test_round_trip_vietnamese(self):
        merges = train(TEXT, 200)
        text = "trà đào cam sả, cà phê muối và một món chưa từng thấy: phở"
        self.assertEqual(decode(encode(text, merges)), text)

    def test_frequent_words_become_one_token(self):
        merges = train(TEXT, 300)
        self.assertEqual(encode_word("cà", merges), ["cà" + END])
        self.assertEqual(encode_word("phê", merges), ["phê" + END])
        self.assertEqual(encode_word("thanh", merges), ["thanh" + END])
        few = len(encode(TEXT, train(TEXT, 20)))
        many = len(encode(TEXT, merges))
        self.assertLess(many, few * 0.6)
